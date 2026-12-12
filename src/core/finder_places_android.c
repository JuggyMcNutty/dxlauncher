/* Where the game is on Android, in this order: Games/DeusEx on the shared
 * storage (/sdcard/Games/DeusEx, where Port Ex Machina's deploy --game
 * copies it), then each storage volume -- the shared storage, and each
 * card and drive under /storage -- its top and its folders three down, as a
 * player copies the game onto one (Games, Download, Deus Ex). No store
 * installs Deus Ex there. Everything is readable with All-files access
 * alone, which the first run asks for. The looking is core/finder.c's.
 */
#include "core/finder_places.h"
#include "core/paths.h"
#include "platform/fs.h"

#include <dirent.h>
#include <stdlib.h>
#include <string.h>

#define FOUND_FOLDER "the games folder"
#define FOUND_DRIVE  "on the storage"

/* The shared storage; the others are each folder under /storage but its
 * own aliases (emulated, self) */
#define SHARED "/storage/emulated/0"

void dxl_finder_setup(finder *f, const dxl_finder_where *w) {
    f->home = w->home ? w->home : dxl_fs_home();
    f->config = w->config_home;
    f->data = w->data_home;
    f->wineprefix = NULL;
    f->media = w->media;   /* a test's tops, else none: the volumes are read below */
    f->mounts = NULL;
}

static void volume(finder *f, const char *top) {
    if (dxl_finder_stopped(f)) return;
    dxl_finder_drive(f, FOUND_DRIVE, top);
    dxl_finder_within(f, FOUND_DRIVE, top, 3);
}

void dxl_finder_places(finder *f) {
    if (f->media) {
        for (size_t i = 0; f->media[i] && !dxl_finder_stopped(f); i++) volume(f, f->media[i]);
        return;
    }
    dxl_finder_add(f, FOUND_FOLDER, SHARED "/Games/DeusEx", 0);
    volume(f, SHARED);
    DIR *d = opendir("/storage");
    if (!d) return;
    struct dirent *e;
    while ((e = readdir(d)) && !dxl_finder_stopped(f)) {
        if (e->d_name[0] == '.' || !strcmp(e->d_name, "emulated") || !strcmp(e->d_name, "self")) continue;
        char *top = dxl_path_join("/storage", e->d_name);
        volume(f, top);
        free(top);
    }
    closedir(d);
}
