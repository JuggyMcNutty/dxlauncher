#include "platform/governors.h"

#include <ctype.h>
#include <dirent.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* dir/name; 0 where it does not fit. */
static int join(char *out, size_t size, const char *dir, const char *name) {
    int n = snprintf(out, size, "%s/%s", dir, name);
    return n > 0 && (size_t)n < size;
}

/* A sysfs file's first line without its end; 0 where there is none. */
static int first_line(const char *dir, const char *name, char *out, size_t size) {
    char path[700];
    out[0] = '\0';
    if (!join(path, sizeof path, dir, name)) return 0;
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    if (!fgets(out, (int)size, f)) out[0] = '\0';
    fclose(f);
    size_t n = strcspn(out, "\r\n");
    while (n && (out[n - 1] == ' ' || out[n - 1] == '\t')) n--;
    out[n] = '\0';
    return n > 0;
}

/* Its number; 0 where it is none. */
static int number(const char *dir, const char *name, unsigned long long *out) {
    char text[64], *end;
    if (!first_line(dir, name, text, sizeof text)) return 0;
    *out = strtoull(text, &end, 10);
    return end != text && *end == '\0';
}

/* More of the line, never past its end. */
static void add(char *buf, size_t size, const char *fmt, ...) {
    size_t at = strlen(buf);
    if (at + 1 >= size) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + at, size - at, fmt, ap);
    va_end(ap);
}

/* A clock in MHz, to the nearest, from one in unit of a MHz. */
static unsigned long long mhz(unsigned long long clock, unsigned long long unit) {
    return clock / unit + (clock % unit >= unit / 2);
}

/* Of a list more than this many, the rest are counted. */
#define SAID 4

/* What one policy or device says, its clocks in MHz. */
typedef struct {
    char               name[64], governor[32];
    int                has_now, has_range, has_top;
    unsigned long long now, low, high, top;
} part;

static void say(char *buf, size_t size, const part *p) {
    add(buf, size, "%s%s", buf[0] ? "; " : "", p->name);
    if (p->governor[0]) add(buf, size, " %s", p->governor);
    if (p->has_now) add(buf, size, " %llu MHz", p->now);
    if (p->has_range) add(buf, size, "%s%llu-%llu", p->has_now ? ", " : " ", p->low, p->high);
    if (p->has_top && (p->has_now || p->has_range)) add(buf, size, " of %llu", p->top);
    if (p->has_range && !p->has_now) add(buf, size, " MHz");
}

/* A cpufreq policy's folder: its clocks are in kHz. */
static void policy(char *buf, size_t size, const char *dir, unsigned first_core) {
    part p;
    memset(&p, 0, sizeof p);
    snprintf(p.name, sizeof p.name, "cpu%u", first_core);
    first_line(dir, "scaling_governor", p.governor, sizeof p.governor);
    unsigned long long low = 0, high = 0;
    p.has_now = number(dir, "scaling_cur_freq", &p.now);
    p.has_range = number(dir, "scaling_min_freq", &low) && number(dir, "scaling_max_freq", &high);
    p.has_top = number(dir, "cpuinfo_max_freq", &p.top);
    p.now = mhz(p.now, 1000);
    p.low = mhz(low, 1000);
    p.high = mhz(high, 1000);
    p.top = mhz(p.top, 1000);
    if (p.governor[0] || p.has_now || p.has_range) say(buf, size, &p);
}

/* A devfreq device's folder: its clocks are in Hz, its top the fastest of
 * those it lists. A limit its kernel leaves unset reads 0, or the largest
 * number there is: the list's slowest or fastest then, or not known. */
static void device(char *buf, size_t size, const char *dir, const char *name) {
    part p;
    memset(&p, 0, sizeof p);
    snprintf(p.name, sizeof p.name, "%.*s", (int)sizeof p.name - 1, name);
    first_line(dir, "governor", p.governor, sizeof p.governor);
    const unsigned long long unset = 1000000000000ull;   /* 1 THz: no clock's */
    unsigned long long low = 0, high = 0, slowest = 0;
    p.has_now = number(dir, "cur_freq", &p.now) && p.now < unset;
    int has_low = number(dir, "min_freq", &low) && low > 0 && low < unset;
    int has_high = number(dir, "max_freq", &high) && high > 0 && high < unset;
    char list[512];
    if (first_line(dir, "available_frequencies", list, sizeof list)) {
        for (char *at = list, *end; *at; at = end) {
            unsigned long long hz = strtoull(at, &end, 10);
            if (end == at) break;
            if (!p.has_top || hz > p.top) p.top = hz;
            if (!p.has_top || hz < slowest) slowest = hz;
            p.has_top = 1;
        }
    }
    if (!has_low && p.has_top) {
        has_low = 1;
        low = slowest;
    }
    if (!has_high && p.has_top) {
        has_high = 1;
        high = p.top;
    }
    p.has_range = has_low && has_high;
    p.now = mhz(p.now, 1000000);
    p.low = mhz(low, 1000000);
    p.high = mhz(high, 1000000);
    p.top = mhz(p.top, 1000000);
    if (p.governor[0] || p.has_now || p.has_range) say(buf, size, &p);
}

/* Whether a devfreq device is the GPU's, by its name: Rockchip's and
 * Allwinner's <address>.gpu, Qualcomm's kgsl-3d0, ARM's mali. */
static int is_gpu(const char *name) {
    char low[64];
    size_t n = 0;
    for (; name[n] && n + 1 < sizeof low; n++) low[n] = (char)tolower((unsigned char)name[n]);
    low[n] = '\0';
    return strstr(low, "gpu") || strstr(low, "kgsl") || strstr(low, "mali");
}

static int by_gpu_then_name(const void *a, const void *b) {
    const char *x = a, *y = b;
    int gx = is_gpu(x), gy = is_gpu(y);
    return gx != gy ? gy - gx : strcmp(x, y);
}

static int by_number(const void *a, const void *b) {
    unsigned x = *(const unsigned *)a, y = *(const unsigned *)b;
    return (x > y) - (x < y);
}

const char *dxl_governors_line(const char *root, char *buf, size_t size) {
    if (!size) return buf;
    buf[0] = '\0';
    if (!root || !*root) root = "/sys";
    char cpu[512], dir[600], text[64];
    if (!join(cpu, sizeof cpu, root, "devices/system/cpu")) return buf;

    if (first_line(cpu, "online", text, sizeof text)) {
        char present[64];
        add(buf, size, "cores %s", text);
        if (first_line(cpu, "present", present, sizeof present) && strcmp(present, text) != 0)
            add(buf, size, " of %s", present);
    }

    unsigned policies[64];
    size_t count = 0, more = 0;
    DIR *d = join(dir, sizeof dir, cpu, "cpufreq") ? opendir(dir) : NULL;
    for (struct dirent *e; d && (e = readdir(d));) {
        unsigned n;
        char junk;
        if (sscanf(e->d_name, "policy%u%c", &n, &junk) != 1) continue;
        if (count < sizeof policies / sizeof *policies) policies[count++] = n;
        else more++;
    }
    if (d) closedir(d);
    qsort(policies, count, sizeof *policies, by_number);
    size_t before = strlen(buf);
    for (size_t i = 0; i < count && i < SAID; i++) {
        snprintf(text, sizeof text, "cpufreq/policy%u", policies[i]);
        if (join(dir, sizeof dir, cpu, text)) policy(buf, size, dir, policies[i]);
    }
    /* The rest counted, after those said: a count alone says nothing. */
    if (count > SAID && strlen(buf) > before) add(buf, size, "; and %zu more", count - SAID + more);
    /* A kernel with no policy folders: the first core's own. */
    if (!count && join(dir, sizeof dir, cpu, "cpu0/cpufreq")) policy(buf, size, dir, 0);

    char names[32][64];
    count = more = 0;
    char devfreq[512];
    d = join(devfreq, sizeof devfreq, root, "class/devfreq") ? opendir(devfreq) : NULL;
    for (struct dirent *e; d && (e = readdir(d));) {
        size_t len = strlen(e->d_name);
        if (e->d_name[0] == '.' || len >= sizeof names[0]) continue;
        if (count < sizeof names / sizeof *names) memcpy(names[count++], e->d_name, len + 1);
        else more++;
    }
    if (d) closedir(d);
    qsort(names, count, sizeof *names, by_gpu_then_name);
    before = strlen(buf);
    for (size_t i = 0; i < count && i < SAID; i++)
        if (join(dir, sizeof dir, devfreq, names[i])) device(buf, size, dir, names[i]);
    if (count > SAID && strlen(buf) > before) add(buf, size, "; and %zu more", count - SAID + more);
    return buf;
}
