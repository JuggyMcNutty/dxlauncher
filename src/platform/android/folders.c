/* Android's folders for the launcher's own (platform/folders.h): the app's
 * files folder, which the activity names, with XDG's base directories
 * under it as the desktop's (config, local/share, local/state, cache), so
 * the launcher's tree is the desktop's there; the app's own, which no
 * other app reads.
 */
#define _GNU_SOURCE
#include "platform/folders.h"
#include "platform/android/jni.h"
#include "core/paths.h"

#include <stdlib.h>
#include <string.h>

int dxl_app_folders_get(const char *app, dxl_app_folders *f, dxl_err *err) {
    (void)err;
    memset(f, 0, sizeof *f);
    char *home = dxl_android_files_dir();
    char *config = dxl_path_join(home, ".config");
    char *state = dxl_path_join(home, ".local/state");
    char *cache = dxl_android_cache_dir();
    f->data_home = dxl_path_join(home, ".local/share");
    f->config = dxl_path_join(config, app);
    f->data = dxl_path_join(f->data_home, app);
    f->state = dxl_path_join(state, app);
    f->cache = dxl_path_join(cache, app);
    free(home);
    free(config);
    free(state);
    free(cache);
    return 0;
}

void dxl_app_folders_free(dxl_app_folders *f) {
    if (!f) return;
    free(f->config);
    free(f->data);
    free(f->state);
    free(f->cache);
    free(f->data_home);
    memset(f, 0, sizeof *f);
}
