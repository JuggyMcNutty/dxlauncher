#define _FILE_OFFSET_BITS 64
#define _GNU_SOURCE
#include "core/inno.h"
#include "core/decode.h"
#include "core/sha1.h"

#include <zlib.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define V DXL_INNO_V
#define PIECE 65536

/* ---- bytes: little-endian, and never past the end ------------------------- */

typedef struct {
    const uint8_t *p, *end;
    int            bad;   /* a read ran past the end: each read after gives nothing */
} rd;

static uint16_t le16(const uint8_t *q) { return (uint16_t)(q[0] | q[1] << 8); }
static uint32_t le32(const uint8_t *q) {
    return (uint32_t)q[0] | (uint32_t)q[1] << 8 | (uint32_t)q[2] << 16 | (uint32_t)q[3] << 24;
}

static const uint8_t *take(rd *r, size_t n) {
    if (r->bad || (size_t)(r->end - r->p) < n) {
        r->bad = 1;
        return NULL;
    }
    const uint8_t *q = r->p;
    r->p += n;
    return q;
}
static uint8_t get8(rd *r) {
    const uint8_t *q = take(r, 1);
    return q ? q[0] : 0;
}
static uint16_t get16(rd *r) {
    const uint8_t *q = take(r, 2);
    return q ? le16(q) : 0;
}
static uint32_t get32(rd *r) {
    const uint8_t *q = take(r, 4);
    return q ? le32(q) : 0;
}
static uint64_t get64(rd *r) {
    uint64_t lo = get32(r);
    uint64_t hi = get32(r);
    return lo | hi << 32;
}
static void skip(rd *r, size_t n) { (void)take(r, n); }
/* Strings as Inno keeps them: 4 bytes of length, then the bytes. */
static void skip_strings(rd *r, uint32_t n) {
    while (n-- > 0 && !r->bad) skip(r, get32(r));
}

/* UTF-16LE as UTF-8; a lone surrogate as U+FFFD. */
static char *utf8_of(const uint8_t *q, size_t n) {
    char *out = dxl_xmalloc(n / 2 * 3 + 1);
    size_t o = 0;
    for (size_t i = 0; i + 1 < n; i += 2) {
        uint32_t c = le16(q + i);
        if (c >= 0xd800 && c < 0xdc00 && i + 3 < n && le16(q + i + 2) >= 0xdc00 && le16(q + i + 2) < 0xe000) {
            c = 0x10000 + ((c - 0xd800) << 10) + (le16(q + i + 2) - 0xdc00u);
            i += 2;
        } else if (c >= 0xd800 && c < 0xe000) {
            c = 0xfffd;
        }
        if (c < 0x80) {
            out[o++] = (char)c;
        } else if (c < 0x800) {
            out[o++] = (char)(0xc0 | c >> 6);
            out[o++] = (char)(0x80 | (c & 0x3f));
        } else if (c < 0x10000) {
            out[o++] = (char)(0xe0 | c >> 12);
            out[o++] = (char)(0x80 | (c >> 6 & 0x3f));
            out[o++] = (char)(0x80 | (c & 0x3f));
        } else {
            out[o++] = (char)(0xf0 | c >> 18);
            out[o++] = (char)(0x80 | (c >> 12 & 0x3f));
            out[o++] = (char)(0x80 | (c >> 6 & 0x3f));
            out[o++] = (char)(0x80 | (c & 0x3f));
        }
    }
    out[o] = '\0';
    return out;
}
static char *text(rd *r) {
    uint32_t n = get32(r);
    const uint8_t *q = take(r, n);
    return q ? utf8_of(q, n) : dxl_xstrdup("");
}

/* ---- the loader's table, in the exe's resources --------------------------- */

static int read_at(FILE *f, uint64_t at, void *buf, size_t n) {
    return fseeko(f, (off_t)at, SEEK_SET) == 0 && fread(buf, 1, n, f) == n ? 0 : -1;
}

typedef struct {
    uint32_t vaddr, vsize, raw;
} section;

static int file_offset(const section *s, int n, uint32_t rva, uint64_t *at) {
    for (int i = 0; i < n; i++)
        if (rva >= s[i].vaddr && rva - s[i].vaddr < s[i].vsize) {
            *at = (uint64_t)rva - s[i].vaddr + s[i].raw;
            return 0;
        }
    return -1;
}

/* In a resource directory at dir: the entry of id (any: the first), its
 * offset word. -1 when there is none. */
static int resource_entry(const uint8_t *rs, uint32_t len, uint32_t dir, int any, uint32_t id, uint32_t *to) {
    if (dir > len || len - dir < 16) return -1;
    uint32_t n = (uint32_t)le16(rs + dir + 12) + le16(rs + dir + 14);
    for (uint32_t i = 0; i < n; i++) {
        uint32_t e = dir + 16 + 8 * i;
        if (e > len || len - e < 8) return -1;
        if (any || (!(le32(rs + e) & 0x80000000u) && le32(rs + e) == id)) {
            *to = le32(rs + e + 4);
            return 0;
        }
    }
    return -1;
}

/* The PE's resource RT_RCDATA (10), 11111, any language: its place in the
 * file and its size. -1 when it has none. */
static int loader_resource(FILE *f, uint64_t *at, uint32_t *size) {
    uint8_t h[64], pe[24], opt[256], sh[40];
    section s[96];
    if (read_at(f, 0, h, 64) != 0 || h[0] != 'M' || h[1] != 'Z') return -1;
    uint32_t pe_at = le32(h + 0x3c);
    if (read_at(f, pe_at, pe, 24) != 0 || memcmp(pe, "PE\0\0", 4) != 0) return -1;
    int nsec = le16(pe + 6);
    uint16_t optsize = le16(pe + 20);
    if (nsec > 96 || optsize < 2 || optsize > sizeof opt || read_at(f, (uint64_t)pe_at + 24, opt, optsize) != 0)
        return -1;
    size_t dirs = le16(opt) == 0x20b ? 112 : 96;   /* the data directories: PE32+'s, PE32's */
    if (optsize < dirs + 24 || le32(opt + dirs - 4) < 3) return -1;
    uint32_t rva = le32(opt + dirs + 16), rsize = le32(opt + dirs + 20);
    for (int i = 0; i < nsec; i++) {
        if (read_at(f, (uint64_t)pe_at + 24 + optsize + 40u * (unsigned)i, sh, 40) != 0) return -1;
        s[i].vsize = le32(sh + 8) > le32(sh + 16) ? le32(sh + 8) : le32(sh + 16);
        s[i].vaddr = le32(sh + 12);
        s[i].raw = le32(sh + 20);
    }
    uint64_t base;
    if (rsize < 16 || rsize > (16u << 20) || file_offset(s, nsec, rva, &base) != 0) return -1;
    uint8_t *rs = dxl_xmalloc(rsize);
    uint32_t t, name, lang;
    int ok = read_at(f, base, rs, rsize) == 0 && resource_entry(rs, rsize, 0, 0, 10, &t) == 0 &&
             (t & 0x80000000u) && resource_entry(rs, rsize, t & 0x7fffffffu, 0, 11111, &name) == 0 &&
             (name & 0x80000000u) && resource_entry(rs, rsize, name & 0x7fffffffu, 1, 0, &lang) == 0 &&
             !(lang & 0x80000000u) && lang <= rsize - 16 && file_offset(s, nsec, le32(rs + lang), at) == 0;
    if (ok) *size = le32(rs + lang + 4);
    free(rs);
    return ok ? 0 : -1;
}

/* The loader's table's magic, Inno Setup 5.1.5's and after, and a variant's. */
static const uint8_t magics[2][12] = {
    { 'r', 'D', 'l', 'P', 't', 'S', 0xcd, 0xe6, 0xd7, '{', 0x0b, '*' },
    { 'n', 'S', '5', 'W', '7', 'd', 'T', 0x83, 0xaa, 0x1b, 0x0f, 'j' },
};

/* Where the setup's headers and its data begin in the exe: the table's
 * magic (12), revision, a word not used, the exe's place, size and CRC
 * (4 each), the headers' place, the data's, its CRC-32. */
static int loader(FILE *f, uint32_t *headers, uint32_t *data, dxl_err *err) {
    uint64_t at;
    uint32_t size;
    uint8_t t[44];
    if (loader_resource(f, &at, &size) != 0 || size < 44 || read_at(f, at, t, 44) != 0) {
        dxl_err_set(err, "no installer of Inno Setup's: it has no setup loader");
        return -1;
    }
    if (memcmp(t, magics[0], 12) != 0 && memcmp(t, magics[1], 12) != 0) {
        dxl_err_set(err, "an installer of an Inno Setup DXLauncher does not read: its loader is not 5.1.5's or later");
        return -1;
    }
    if (crc32(0, t, 40) != le32(t + 40)) {
        dxl_err_set(err, "its setup loader is damaged");
        return -1;
    }
    *headers = le32(t + 32);
    *data = le32(t + 36);
    return 0;
}

/* ---- the data version ------------------------------------------------------ */

/* "Inno Setup Setup Data (a.b.c[.d])[ (u)]": the version, and whether the
 * setup's text is UTF-16 (6.x's always is). -1 for other text. */
static int data_version(const char *s, uint32_t *v, int *unicode) {
    static const char lead[] = "Inno Setup Setup Data (";
    unsigned a, b, c, d = 0;
    if (strncmp(s, lead, sizeof lead - 1) != 0 || sscanf(s + sizeof lead - 1, "%u.%u.%u.%u", &a, &b, &c, &d) < 3)
        return -1;
    if (a > 255 || b > 255 || c > 255 || d > 255) return -1;
    *v = V(a, b, c, d);
    *unicode = strstr(s, "(u)") || strstr(s, "(U)") || a >= 6;
    return 0;
}

/* The layouts a version's text stands for, in the order they are tried:
 * 5.5.7's (and 5.5.8's, not Inno's own) for 5.6.0's too, Inno Setup 5.6.0
 * and 5.6.1 having kept 5.5.7's text. */
static int layouts(uint32_t v, uint32_t out[2]) {
    if (v == V(5, 5, 7, 0) || v == V(5, 5, 8, 0)) {
        out[0] = V(5, 5, 7, 0);
        out[1] = V(5, 6, 0, 0);
        return 2;
    }
    out[0] = v;
    return 1;
}

/* ---- a block of the headers ------------------------------------------------ */

/* A block: CRC-32 of the next 5 bytes, the bytes stored, 1 when LZMA-packed;
 * then those bytes, in pieces of 4 KiB each after its CRC-32, the last
 * shorter. Its bytes, decoded, into *out (malloc'd). -1 with why. */
static int block(FILE *f, uint8_t **out, size_t *len, dxl_err *err) {
    uint8_t h[9];
    *out = NULL;
    *len = 0;
    if (fread(h, 1, 9, f) != 9 || crc32(0, h + 4, 5) != le32(h)) {
        dxl_err_set(err, "its setup's header is damaged or cut short");
        return -1;
    }
    uint32_t stored = le32(h + 4);
    if (stored > (256u << 20)) {
        dxl_err_set(err, "its setup's header is damaged: %u bytes", stored);
        return -1;
    }
    uint8_t *raw = dxl_xmalloc(stored ? stored : 1);
    size_t n = 0;
    if (fread(raw, 1, stored, f) != stored) goto damaged;
    for (size_t at = 0; at < stored;) {
        if (stored - at < 5) goto damaged;
        size_t k = stored - at - 4 < 4096 ? stored - at - 4 : 4096;
        if (crc32(0, raw + at + 4, (uInt)k) != le32(raw + at)) goto damaged;
        memmove(raw + n, raw + at + 4, k);
        n += k;
        at += 4 + k;
    }
    if (!h[8]) {
        *out = raw;
        *len = n;
        return 0;
    }
    dxl_decoder *d = dxl_decoder_new(DXL_DECODE_LZMA1);
    size_t cap = n * 4 + PIECE, olen = 0;
    uint8_t *o = dxl_xmalloc(cap);
    const uint8_t *p = raw;
    size_t left = n;
    for (;;) {
        if (cap - olen < PIECE) o = dxl_xrealloc(o, cap *= 2);
        size_t made;
        int r = dxl_decoder_run(d, &p, &left, o + olen, cap - olen, &made, err);
        olen += made;
        if (r < 0) {
            dxl_decoder_free(d);
            free(o);
            free(raw);
            return -1;
        }
        if (r == 1 || (!made && !left)) break;
    }
    dxl_decoder_free(d);
    free(raw);
    *out = o;
    *len = olen;
    return 0;
damaged:
    free(raw);
    dxl_err_set(err, "its setup's header is damaged");
    return -1;
}

/* ---- the setup's header and its entries ----------------------------------- */

/* Whether s names gog.com, in any case: GOG's installers do, as publisher
 * or in their addresses. */
static int names_gog(const char *s) {
    for (; *s; s++) {
        size_t i = 0;
        while (i < 7 && s[i] && (s[i] | 0x20) == "gog.com"[i]) i++;
        if (i == 7) return 1;
    }
    return 0;
}

#define WINVER 20      /* a range of Windows' versions: 9x's and NT's build, minor, major, NT's pack, twice */
#define CONDITIONS 6   /* an entry's Components, Tasks, Languages, Check, AfterInstall, BeforeInstall */

/* The header's options, a set of flags as Delphi stores one: how many the
 * layout has, in order, and which says the files are encrypted. */
static int setup_flags(uint32_t v, int *encrypted) {
    int n = 0;
    n += 5;                                  /* DisableStartupPrompt, CreateAppDir, AllowNoIcons, AlwaysRestart,
                                                AlwaysUsePersonalGroup */
    if (v < V(6, 4, 0, 1)) n += 4;           /* WindowVisible, WindowShowCaption, WindowResizable,
                                                WindowStartMaximized */
    n += 4;                                  /* EnableDirDoesntExistWarning, Password, AllowRootDirectory,
                                                DisableFinishedPage */
    if (v < V(5, 6, 1, 0)) n += 1;           /* ChangesAssociations */
    n += 1;                                  /* UsePreviousAppDir */
    if (v < V(6, 4, 0, 1)) n += 1;           /* BackColorHorizontal */
    n += 3;                                  /* UsePreviousGroup, UpdateUninstallLogAppName, UsePreviousSetupType */
    n += 6;                                  /* DisableReadyMemo, AlwaysShowComponentsList, FlatComponentsList,
                                                ShowComponentSizes, UsePreviousTasks, DisableReadyPage */
    n += 2;                                  /* AlwaysShowDirOnReadyPage, AlwaysShowGroupOnReadyPage */
    n += 1;                                  /* AllowUNCPath */
    n += 2;                                  /* UserInfoPage, UsePreviousUserInfo */
    n += 3;                                  /* UninstallRestartComputer, RestartIfNeededByRun, ShowTasksTreeLines */
    n += 2;                                  /* AllowCancelDuringInstall, WizardImageStretch */
    n += 2;                                  /* AppendDefaultDirName, AppendDefaultGroupName */
    *encrypted = n++;                        /* EncryptionUsed */
    if (v < V(5, 6, 1, 0)) n += 1;           /* ChangesEnvironment */
    n += 4;                                  /* SetupLogging, SignedUninstaller, UsePreviousLanguage,
                                                DisableWelcomePage */
    n += 3;                                  /* CloseApplications, RestartApplications, AllowNetworkDrive */
    if (v >= V(5, 5, 7, 0)) n += 1;          /* ForceCloseApplications */
    if (v >= V(6, 0, 0, 0)) n += 3;          /* AppNameHasConsts, UsePreviousPrivileges, WizardResizable */
    if (v >= V(6, 3, 0, 0)) n += 1;          /* UninstallLogging */
    return n;
}

/* A set's bytes: one for each 8 flags, but 3 bytes are stored as 4. */
static size_t set_bytes(int flags) {
    size_t n = ((size_t)flags + 7) / 8;
    return n == 3 ? 4 : n;
}

enum { LANGUAGES, MESSAGES, PERMISSIONS, TYPES, COMPONENTS, TASKS, DIRS, FILES, DATA, ICONS, INIS, REGISTRY, DELETES,
       UNINSTALL_DELETES, RUNS, UNINSTALL_RUNS, COUNTS };

/* The first block, as layout v: the header, then each entry, then the
 * wizard's images. 0 when it ends where the block does; *encrypted set,
 * and nothing after the header read, when the files are encrypted. */
static int parse_setup(rd *r, uint32_t v, dxl_inno *out, int *encrypted) {
    uint32_t count[COUNTS];
    out->app_name = text(r);                 /* AppName */
    skip_strings(r, 3);                      /* AppVerName, AppId, AppCopyright */
    out->app_publisher = text(r);            /* AppPublisher */
    char *urls[4];                           /* AppPublisherURL, AppSupportPhone, AppSupportURL, AppUpdatesURL */
    for (int i = 0; i < 4; i++) urls[i] = text(r);
    out->gog = names_gog(out->app_publisher) || names_gog(urls[0]) || names_gog(urls[2]) || names_gog(urls[3]);
    for (int i = 0; i < 4; i++) free(urls[i]);
    out->app_version = text(r);              /* AppVersion */
    skip_strings(r, 17);                     /* DefaultDirName, DefaultGroupName, BaseFilename, UninstallFilesDir,
                                                UninstallDisplayName, UninstallDisplayIcon, AppMutex,
                                                DefaultUserInfoName, -Org, -Serial, AppReadmeFile, AppContact,
                                                AppComments, AppModifyPath, CreateUninstallRegKey, Uninstallable,
                                                CloseApplicationsFilter */
    if (v >= V(5, 5, 6, 0)) skip_strings(r, 1);   /* SetupMutex */
    if (v >= V(5, 6, 1, 0)) skip_strings(r, 2);   /* ChangesEnvironment, ChangesAssociations */
    if (v >= V(6, 3, 0, 0)) skip_strings(r, 2);   /* ArchitecturesAllowed, ArchitecturesInstallIn64BitMode */
    skip_strings(r, 4);                      /* LicenseText, InfoBeforeText, InfoAfterText, CompiledCodeText */
    for (int i = 0; i < COUNTS; i++) count[i] = get32(r);
    skip(r, WINVER);                         /* MinVersion, OnlyBelowVersion */
    if (v < V(6, 4, 0, 1)) skip(r, 8);       /* BackColor, BackColor2 */
    if (v < V(5, 5, 7, 0)) skip(r, 4);       /* WizardImageBackColor */
    if (v >= V(6, 0, 0, 0)) skip(r, 9);      /* WizardStyle, WizardSizePercentX, -Y */
    if (v >= V(5, 5, 7, 0)) skip(r, 1);      /* WizardImageAlphaFormat */
    skip(r, 20 + 8);                         /* the password's SHA-1, its salt */
    skip(r, 8 + 4);                          /* ExtraDiskSpaceRequired, SlicesPerDisk */
    skip(r, 3);                              /* UninstallLogMode, DirExistsWarning, PrivilegesRequired */
    if (v >= V(5, 7, 0, 0)) skip(r, 1);      /* PrivilegesRequiredOverridesAllowed */
    skip(r, 2);                              /* ShowLanguageDialog, LanguageDetectionMethod */
    out->compression = get8(r);              /* CompressMethod: DXL_INNO_* */
    if (v < V(6, 3, 0, 0)) skip(r, 2);       /* ArchitecturesAllowed, ArchitecturesInstallIn64BitMode */
    skip(r, 2);                              /* DisableDirPage, DisableProgramGroupPage */
    skip(r, 8);                              /* UninstallDisplaySize */
    int enc, flags = setup_flags(v, &enc);
    const uint8_t *opt = take(r, set_bytes(flags));
    *encrypted = opt && (opt[enc / 8] >> (enc % 8) & 1);
    if (r->bad || *encrypted) return r->bad ? -1 : 0;
    /* No more entries than the block has bytes for (four at the least each). */
    for (int i = 0; i < COUNTS; i++)
        if (count[i] > (size_t)(r->end - r->p) / 4) return -1;

    for (uint32_t i = 0; i < count[LANGUAGES]; i++) {
        skip_strings(r, 10);                 /* Name, LanguageName, the fonts' names (4), Data, the texts (3) */
        skip(r, 4 + 16 + 1);                 /* LanguageID, the fonts' sizes (4), RightToLeft */
    }
    for (uint32_t i = 0; i < count[MESSAGES]; i++) {
        skip_strings(r, 2);                  /* Name, Value */
        skip(r, 4);                          /* LangIndex */
    }
    skip_strings(r, count[PERMISSIONS]);     /* each a string */
    for (uint32_t i = 0; i < count[TYPES]; i++) {
        skip_strings(r, 4);                  /* Name, Description, Languages, Check */
        skip(r, WINVER + 1 + 1 + 8);         /* versions, Options, Typ, Size */
    }
    for (uint32_t i = 0; i < count[COMPONENTS]; i++) {
        skip_strings(r, 5);                  /* Name, Description, Types, Languages, Check */
        skip(r, 8 + 4 + 1 + WINVER + 1 + 8); /* ExtraDiskSpaceRequired, Level, Used, versions, Options, Size */
    }
    for (uint32_t i = 0; i < count[TASKS]; i++) {
        skip_strings(r, 6);                  /* Name, Description, GroupDescription, Components, Languages, Check */
        skip(r, 4 + 1 + WINVER + 1);         /* Level, Used, versions, Options */
    }
    for (uint32_t i = 0; i < count[DIRS]; i++) {
        skip_strings(r, 1 + CONDITIONS);     /* DirName, conditions */
        skip(r, 4 + WINVER + 2 + 1);         /* Attribs, versions, PermissionsEntry, Options */
    }
    out->files = dxl_xmalloc((count[FILES] ? count[FILES] : 1) * sizeof *out->files);
    memset(out->files, 0, (count[FILES] ? count[FILES] : 1) * sizeof *out->files);
    for (uint32_t i = 0; i < count[FILES] && !r->bad; i++) {
        dxl_inno_file *e = &out->files[out->file_count++];
        skip_strings(r, 1);                  /* SourceFilename */
        e->dest = text(r);                   /* DestName */
        skip_strings(r, 2 + 4);              /* InstallFontName, StrongAssemblyName; Components, Tasks, Languages,
                                                Check */
        e->after_install = text(r);          /* AfterInstall */
        e->before_install = text(r);         /* BeforeInstall */
        skip(r, WINVER);
        e->data = get32(r);                  /* LocationEntry */
        skip(r, 4 + 8 + 2 + 4);              /* Attribs, ExternalSize, PermissionsEntry, Options (32 flags) */
        e->user_file = get8(r) == 0;         /* FileType: 0 a file of the app's, 1 the uninstaller */
    }
    for (uint32_t i = 0; i < count[ICONS]; i++) {
        skip_strings(r, 6 + CONDITIONS + 1); /* IconName, Filename, Parameters, WorkingDir, IconFilename, Comment;
                                                conditions; AppUserModelID */
        if (v >= V(6, 1, 0, 0)) skip(r, 16); /* AppUserModelToastActivatorCLSID */
        skip(r, WINVER + 4 + 4 + 1 + 2 + 1); /* versions, IconIndex, ShowCmd, CloseOnExit, HotKey, Options */
    }
    for (uint32_t i = 0; i < count[INIS]; i++) {
        skip_strings(r, 4 + CONDITIONS);     /* Filename, Section, Entry, Value; conditions */
        skip(r, WINVER + 1);                 /* versions, Options */
    }
    for (uint32_t i = 0; i < count[REGISTRY]; i++) {
        skip_strings(r, 3 + CONDITIONS);     /* Subkey, ValueName, ValueData; conditions */
        skip(r, WINVER + 4 + 2 + 1 + 2);     /* versions, RootKey, PermissionsEntry, Typ, Options */
    }
    for (uint32_t i = 0; i < count[DELETES] + count[UNINSTALL_DELETES]; i++) {
        skip_strings(r, 1 + CONDITIONS);     /* Name; conditions */
        skip(r, WINVER + 1);                 /* versions, DeleteType */
    }
    for (uint32_t i = 0; i < count[RUNS] + count[UNINSTALL_RUNS]; i++) {
        skip_strings(r, 7 + CONDITIONS);     /* Name, Parameters, WorkingDir, RunOnceId, StatusMsg, Verb,
                                                Description; conditions */
        skip(r, WINVER + 4 + 1 + 2);         /* versions, ShowCmd, Wait, Options */
    }
    for (int k = 0; k < 2; k++)              /* the wizard's images, large and small: a count of them from 5.6.0 */
        skip_strings(r, v >= V(5, 6, 0, 0) ? get32(r) : 1);
    if (out->compression == DXL_INNO_ZLIB || out->compression == DXL_INNO_BZIP2)
        skip_strings(r, 1);                  /* the decompressor's DLL */
    if (r->bad || r->p != r->end) return -1;
    out->data = dxl_xmalloc((count[DATA] ? count[DATA] : 1) * sizeof *out->data);
    memset(out->data, 0, (count[DATA] ? count[DATA] : 1) * sizeof *out->data);
    out->data_count = count[DATA];
    return 0;
}

/* The second block: each file's data entry. 0 when it ends where the
 * block does; *encrypted set when one's chunk is. */
static int parse_data(rd *r, uint32_t v, dxl_inno *out, int *encrypted) {
    for (size_t i = 0; i < out->data_count; i++) {
        dxl_inno_data *d = &out->data[i];
        d->slice = get32(r);                 /* FirstSlice */
        skip(r, 4);                          /* LastSlice */
        d->chunk = get32(r);                 /* StartOffset */
        d->offset = get64(r);                /* ChunkSuboffset */
        d->size = get64(r);                  /* OriginalSize */
        d->chunk_size = get64(r);            /* ChunkCompressedSize */
        const uint8_t *h = take(r, 20);      /* SHA1Sum */
        if (h) memcpy(d->sha1, h, 20);
        skip(r, 8 + 4 + 4);                  /* TimeStamp, FileVersionMS, FileVersionLS */
        uint16_t fl = get16(r);              /* Flags: VersionInfoValid, VersionInfoNotValid, TimeStampInUTC,
                                                IsUninstExe, CallInstructionOptimized, Touch, ChunkEncrypted,
                                                ChunkCompressed, SolidBreak, (Sign, SignOnce) */
        d->call_filter = fl >> 4 & 1;
        if (fl >> 6 & 1) *encrypted = 1;
        d->compressed = fl >> 7 & 1;
        if (v >= V(6, 3, 0, 0)) skip(r, 1);  /* Sign */
    }
    return r->bad || r->p != r->end ? -1 : 0;
}

void dxl_inno_free(dxl_inno *in) {
    for (size_t i = 0; i < in->file_count; i++) {
        free(in->files[i].dest);
        free(in->files[i].before_install);
        free(in->files[i].after_install);
    }
    free(in->files);
    free(in->data);
    free(in->app_name);
    free(in->app_version);
    free(in->app_publisher);
    free(in->path);
    memset(in, 0, sizeof *in);
}

/* The table, the version and its check: the headers' place, *v. */
static int head(FILE *f, uint32_t *v, uint32_t *data, char vs[65], dxl_err *err) {
    uint32_t headers;
    int unicode;
    if (loader(f, &headers, data, err) != 0) return -1;
    memset(vs, 0, 65);
    if (read_at(f, headers, vs, 64) != 0 || data_version(vs, v, &unicode) != 0) {
        dxl_err_set(err, "its setup's data version is not Inno Setup's");
        return -1;
    }
    if (!unicode || *v < V(5, 5, 0, 0) || *v >= V(6, 4, 0, 0)) {
        dxl_err_set(err, "made by an Inno Setup DXLauncher does not read (%s; it reads 5.5.0 to 6.3, unicode)", vs);
        return -1;
    }
    return 0;
}

int dxl_inno_open(const char *path, dxl_inno *out, dxl_err *err) {
    memset(out, 0, sizeof *out);
    FILE *f = fopen(path, "rb");
    if (!f) {
        dxl_err_set(err, "%s", strerror(errno));
        return -1;
    }
    uint8_t *b1 = NULL, *b2 = NULL;
    size_t l1, l2;
    uint32_t v, data, tries[2];
    int ok = 0, encrypted = 0;
    char vs[65];
    if (head(f, &v, &data, vs, err) != 0 || block(f, &b1, &l1, err) != 0 || block(f, &b2, &l2, err) != 0)
        goto done;
    int n = layouts(v, tries);
    for (int i = 0; i < n && !ok && !encrypted; i++) {
        dxl_inno_free(out);
        rd r1 = { b1, b1 + l1, 0 }, r2 = { b2, b2 + l2, 0 };
        if (parse_setup(&r1, tries[i], out, &encrypted) == 0 && !encrypted &&
            parse_data(&r2, tries[i], out, &encrypted) == 0) {
            out->layout = tries[i];
            ok = 1;
        }
    }
    if (encrypted) {
        dxl_err_set(err, "its files are encrypted");
        ok = 0;
    } else if (!ok) {
        dxl_err_set(err, "its setup's header is not laid out as %s's", vs);
    } else if (data == 0) {
        dxl_err_set(err, "its files are in .bin files beside it, which DXLauncher does not read");
        ok = 0;
    } else if (out->compression > DXL_INNO_LZMA2 || out->compression == DXL_INNO_BZIP2) {
        dxl_err_set(err, "its files are packed with bzip2 or another DXLauncher does not read");
        ok = 0;
    }
    for (size_t i = 0; ok && i < out->file_count; i++)
        if (out->files[i].data != DXL_INNO_NONE && out->files[i].data >= out->data_count) {
            dxl_err_set(err, "its setup's header is damaged: a file has no data");
            ok = 0;
        }
    for (size_t i = 0; ok && i < out->data_count; i++)
        if (out->data[i].slice != 0) {
            dxl_err_set(err, "its files are in .bin files beside it, which DXLauncher does not read");
            ok = 0;
        }
    if (ok) {
        out->path = dxl_xstrdup(path);
        out->data_start = data;
        snprintf(out->version, sizeof out->version, "%s", vs);
    }
done:
    free(b1);
    free(b2);
    fclose(f);
    if (!ok) dxl_inno_free(out);
    return ok ? 0 : -1;
}

/* ---- each file's data ---------------------------------------------------- */

size_t dxl_inno_callfilter_run(dxl_inno_callfilter *f, uint8_t *buf, size_t len, int last) {
    size_t i = 0;
    while (i < len) {
        uint8_t c = buf[i++];
        if (c != 0xe8 && c != 0xe9) continue;
        uint32_t at = f->pos + (uint32_t)(i - 1);
        if (0x10000 - at % 0x10000 < 5) continue;
        if (len - i < 4) {
            if (last) break;
            f->pos += (uint32_t)(i - 1);
            return i - 1;
        }
        uint8_t *a = buf + i;
        if (a[3] == 0x00 || a[3] == 0xff) {
            uint32_t rel = ((uint32_t)a[0] | (uint32_t)a[1] << 8 | (uint32_t)a[2] << 16) - ((at + 5) & 0xffffff);
            a[0] = (uint8_t)rel;
            a[1] = (uint8_t)(rel >> 8);
            a[2] = (uint8_t)(rel >> 16);
            if (rel & 0x800000) a[3] = (uint8_t)~a[3];
        }
        i += 4;
    }
    f->pos += (uint32_t)len;
    return len;
}

typedef struct {
    uint32_t slice, chunk;
    uint64_t offset;
    size_t   entry;
} place;

static int by_place(const void *a, const void *b) {
    const place *x = a, *y = b;
    if (x->slice != y->slice) return x->slice < y->slice ? -1 : 1;
    if (x->chunk != y->chunk) return x->chunk < y->chunk ? -1 : 1;
    if (x->offset != y->offset) return x->offset < y->offset ? -1 : 1;
    return x->entry < y->entry ? -1 : x->entry > y->entry;
}

/* One chunk being decoded: its bytes read a piece at a time. */
typedef struct {
    FILE          *f;
    dxl_decoder   *d;
    uint64_t       raw_left;   /* the chunk's bytes not read yet */
    uint8_t        raw[PIECE];
    const uint8_t *p;          /* read, not decoded yet */
    size_t         n;
    int            ended;
} chunk_rd;

/* want of the chunk's decoded bytes into out. -1 with why. */
static int pull(chunk_rd *c, uint8_t *out, size_t want, dxl_err *err) {
    size_t got = 0;
    while (got < want) {
        if (!c->n && c->raw_left && !c->ended) {
            size_t k = c->raw_left < PIECE ? (size_t)c->raw_left : PIECE;
            if (fread(c->raw, 1, k, c->f) != k) {
                dxl_err_set(err, "it is cut short");
                return -1;
            }
            c->raw_left -= k;
            c->p = c->raw;
            c->n = k;
        }
        size_t made, before = c->n;
        int r = dxl_decoder_run(c->d, &c->p, &c->n, out + got, want - got, &made, err);
        if (r < 0) return -1;
        got += made;
        if (r == 1) c->ended = 1;
        if (!made && (c->ended || c->n == before) && !(c->n == 0 && c->raw_left)) break;
    }
    if (got < want) {
        dxl_err_set(err, "it is damaged: a chunk of its data ends before its files do");
        return -1;
    }
    return 0;
}

/* One entry's bytes: pieces to piece, the call filter undone, its SHA-1
 * checked. 0, 1 stopped, -1 with why. */
static int one_file(chunk_rd *c, const dxl_inno_data *x, size_t entry, uint8_t *buf, dxl_inno_piece piece, void *ctx,
                    dxl_err *err) {
    dxl_sha1 s;
    dxl_inno_callfilter cf = { 0 };
    uint64_t left = x->size;
    size_t held = 0;
    dxl_sha1_init(&s);
    while (left || held) {
        size_t k = left < PIECE ? (size_t)left : PIECE;
        if (k && pull(c, buf + held, k, err) != 0) return -1;
        left -= k;
        size_t len = held + k, done = x->call_filter ? dxl_inno_callfilter_run(&cf, buf, len, left == 0) : len;
        dxl_sha1_update(&s, buf, done);
        if (done && piece(ctx, entry, buf, done) != 0) return 1;
        held = len - done;
        memmove(buf, buf + done, held);
    }
    uint8_t got[20];
    dxl_sha1_final(&s, got);
    if (memcmp(got, x->sha1, 20) != 0) {
        dxl_err_set(err, "it is damaged: a file's checksum is not the one the installer gives");
        return -1;
    }
    return piece(ctx, entry, NULL, 0) != 0 ? 1 : 0;
}

/* The entries of one chunk, in the order of their bytes in it. */
static int one_chunk(const dxl_inno *in, chunk_rd *c, const place *pl, size_t n, const uint8_t *wanted, uint8_t *buf,
                     dxl_inno_piece piece, void *ctx, dxl_err *err) {
    const dxl_inno_data *first = &in->data[pl[0].entry];
    uint8_t magic[4];
    if (read_at(c->f, (uint64_t)in->data_start + first->chunk, magic, 4) != 0 || memcmp(magic, "zlb\x1a", 4) != 0) {
        dxl_err_set(err, "it is damaged: a chunk of its data is not where its header says");
        return -1;
    }
    int kind = !first->compressed                      ? DXL_DECODE_STORED
               : in->compression == DXL_INNO_LZMA2     ? DXL_DECODE_LZMA2
               : in->compression == DXL_INNO_LZMA1     ? DXL_DECODE_LZMA1
               : in->compression == DXL_INNO_ZLIB      ? DXL_DECODE_ZLIB
                                                       : DXL_DECODE_STORED;
    c->d = dxl_decoder_new((dxl_decode_kind)kind);
    c->raw_left = first->chunk_size;
    c->n = 0;
    c->ended = 0;
    uint64_t at = 0;
    int rc = 0;
    for (size_t j = 0; j < n && rc == 0; j++) {
        const dxl_inno_data *x = &in->data[pl[j].entry];
        if (wanted && !wanted[pl[j].entry]) continue;
        if (x->offset < at) {
            dxl_err_set(err, "it is damaged: two of its files overlap");
            rc = -1;
            break;
        }
        while (at < x->offset && rc == 0) {   /* the bytes before it, of files not wanted */
            size_t k = x->offset - at < PIECE ? (size_t)(x->offset - at) : PIECE;
            rc = pull(c, buf, k, err);
            at += k;
        }
        if (rc == 0) rc = one_file(c, x, pl[j].entry, buf, piece, ctx, err);
        at = x->offset + x->size;
    }
    dxl_decoder_free(c->d);
    return rc;
}

int dxl_inno_read(const dxl_inno *in, const uint8_t *wanted, dxl_inno_piece piece, void *ctx, dxl_err *err) {
    place *pl = dxl_xmalloc((in->data_count ? in->data_count : 1) * sizeof *pl);
    for (size_t i = 0; i < in->data_count; i++)
        pl[i] = (place){ in->data[i].slice, in->data[i].chunk, in->data[i].offset, i };
    qsort(pl, in->data_count, sizeof *pl, by_place);
    FILE *f = fopen(in->path, "rb");
    if (!f) {
        dxl_err_set(err, "%s", strerror(errno));
        free(pl);
        return -1;
    }
    chunk_rd *c = dxl_xmalloc(sizeof *c);
    uint8_t *buf = dxl_xmalloc(PIECE + 8);
    c->f = f;
    int rc = 0;
    for (size_t k = 0; k < in->data_count && rc == 0;) {
        size_t e = k;
        int any = 0;
        for (; e < in->data_count && pl[e].slice == pl[k].slice && pl[e].chunk == pl[k].chunk; e++)
            any |= !wanted || wanted[pl[e].entry];
        if (any) rc = one_chunk(in, c, pl + k, e - k, wanted, buf, piece, ctx, err);
        k = e;
    }
    free(buf);
    free(c);
    fclose(f);
    free(pl);
    return rc;
}
