/* Deus Ex from GOG's offline installer for Windows, setup_deus_ex_*.exe,
 * unpacked without running it (core/inno.h reads it): for a player with
 * no Windows and no PC -- Android's, a handheld's -- the game's files out
 * of the installer GOG gives them.
 *
 * Which files: those the installer puts in the game's folder ({app}), and
 * those GOG ships in parts -- each file's parts named in its BeforeInstall
 * and AfterInstall, each part a zlib stream -- put back together, as
 * GOG's installer does; never the installer's own ({tmp}), Windows' ({sys},
 * {commonappdata}, ...), nor GOG's redistributables for Windows
 * (__redist). Two files of one path: the later, as installing them would
 * leave it.
 *
 * Where: a folder holding no game, made when it is not there, on a volume
 * with room for the game. The files go
 * into <dest>/.dxl-unpacking, are checked as an install (core/install.h),
 * then moved up into dest: dest has the whole game or none of it, the
 * installer's own files beside it -- PortMaster's gamedata, where the
 * installer was put -- left as they are. */
#ifndef DXL_INSTALLER_H
#define DXL_INSTALLER_H

#include "core/common.h"
#include "core/inno.h"

#include <stdint.h>

typedef struct dxl_unpack_target dxl_unpack_target;   /* core/installer.c's */

typedef struct {
    dxl_inno           inno;
    char             **paths;    /* each of the game's files, where it goes: "System/Core.u"; NULL, dropped */
    uint64_t          *sizes;
    size_t             count;    /* of paths, the dropped among them */
    size_t             files;    /* the game's files... */
    uint64_t           bytes;    /* ...and their bytes */
    dxl_unpack_target *targets;  /* where each data entry's bytes go */
    size_t             target_count;
} dxl_installer;

/* path read as an installer of Deus Ex: 0, or -1 with why -- not one
 * core/inno.h reads, a file of it that would go outside the game's folder,
 * or not Deus Ex's (no System\DeusEx.exe in it). */
int  dxl_installer_open(const char *path, dxl_installer *out, dxl_err *err);
void dxl_installer_free(dxl_installer *in);

/* GOG's installers of Deus Ex in dir, by their name -- setup_deus_ex*.exe,
 * in any case -- not in the folders in it: at most max of them, sorted, their
 * paths into out (caller frees each); how many. */
int dxl_installer_list(const char *dir, char **out, int max);

/* How far an unpack is: the files and bytes written of the totals.
 * Nonzero stops it. */
typedef int (*dxl_unpack_progress)(void *ctx, int files, int files_total, long long bytes, long long bytes_total);

/* Whether in's game fits where dest is, room the bytes free there
 * (platform/fs.h's dxl_fs_free_space): 0, or -1 with why. */
int dxl_installer_fits(const dxl_installer *in, const char *dest, unsigned long long room, dxl_err *err);

/* Where the game goes when the player chooses the folder dir for it: dir
 * itself when it holds nothing, else a folder Deus Ex in it (caller
 * frees). */
char *dxl_installer_dest_in(const char *dir);

/* in's game written into dest (progress may be NULL): 0; 1 when progress
 * stopped it; -1 with why -- dest holds a game, or a folder or file of the
 * game's name already, or there is not room for it there (asked before
 * anything is written), or a file could not be written ("No space left
 * on device"), or the installer is damaged. Stopped or failed, nothing of the
 * game is left in dest, and dest is gone again when it was made for it. */
int dxl_installer_unpack(const dxl_installer *in, const char *dest, dxl_unpack_progress progress, void *ctx,
                         dxl_err *err);

#endif
