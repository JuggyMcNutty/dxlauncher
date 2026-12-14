/* The launcher's calls into its activity's Java (the port's
 * DXLauncherActivity), by SDL3's JNI environment and activity: the game's
 * start in ":game", its stop, the app's folders and the permission the
 * finder needs. Android's alone (platform/android/).
 */
#ifndef DXL_ANDROID_JNI_H
#define DXL_ANDROID_JNI_H

#include "core/common.h"

/* DXActivity started in ":game" with argv's words (argv[0] the program,
 * passed over), env's NAME=value changes, workdir, its stdout and stderr to
 * log_path, its exit code to end_path as it ends, the launcher's line the
 * abstract socket line (NULL: none), and mode ("capture" for a short run;
 * NULL: the game). -1 with the reason where the activity was not started. */
int dxl_android_start_game(char *const argv[], char *const env[], const char *workdir, const char *log_path,
                           const char *end_path, const char *line, const char *mode, dxl_err *err);

/* The ":game" process stopped at once, whatever it runs. */
void dxl_android_stop_game(void);

/* Whether a ":game" process is there, a run in it or ending. */
int dxl_android_game_process_running(void);

/* The app's own folders: its files folder (the launcher's XDG folders are
 * there) and its cache. Caller frees. */
char *dxl_android_files_dir(void);
char *dxl_android_cache_dir(void);

/* Whether the app may read every file (All-files access); and the system's
 * page that grants it, opened. */
int  dxl_android_all_files(void);
void dxl_android_ask_all_files(void);

#endif
