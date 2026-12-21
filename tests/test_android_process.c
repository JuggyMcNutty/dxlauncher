/* Android's runs in ":game" (src/platform/android/process.c) on the host:
 * the activity's calls (platform/android/jni.h) stood in for by a ":game"
 * of threads, which writes a run's output and its end file as DXActivity
 * does and stays a while after it, as the process does before it exits. A
 * start while it is there is SDL's exit of the run in it (SDLActivity's
 * onCreate), counted here as a collision. In its slow mode (appear_ms)
 * the process comes a while after the start, as an intent the UI thread
 * posts does: a start meanwhile lands in it, and a stop finds none to kill.
 * A game's run may say its lines on the launcher's line first (line_says),
 * as the engine does, and ends with the code end_code names.
 */
#include "test.h"
#include "scratch.h"
#include "platform/process.h"
#include "platform/android/jni.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stddef.h>
#include <time.h>
#include <dirent.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

/* The stand-in ":game": its process there (from a start to a while after
 * its run's end), the runs that met one there, the files each start named. */
static atomic_int game_there, collisions, starts, stop_ignored;
/* The slow mode: how long a start's process takes to come (0: at once),
 * one coming, and the stops so far (a run its process killed writes no
 * more). */
static atomic_int appear_ms, spawning, kills;
/* A game's run: whether it connects to the launcher's line, says its pid
 * and hello and closes it before its end, as an engine that ends at once
 * does; its end file's code. */
static atomic_int line_says, end_code;
static char *cache;
static pthread_mutex_t names_lock = PTHREAD_MUTEX_INITIALIZER;
static char names[16][512];
static int named;

typedef struct {
    char log[512], end[512], word[64], line[128];
    int  run_ms, linger_ms, says, code;
} fake_run;

static void nap(int ms) {
    struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&t, NULL);
}

/* The engine's end of the line, as DXEngine's LauncherLine connects on
 * Android: the abstract name connected to, its pid and hello said, closed. */
static void say_hello(const char *name) {
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    if (fd < 0) return;
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    size_t n = strlen(name);
    if (n > sizeof a.sun_path - 2) n = sizeof a.sun_path - 2;
    memcpy(a.sun_path + 1, name, n);
    socklen_t len = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    if (connect(fd, (struct sockaddr *)&a, len) == 0) {
        char buf[64];
        int k = snprintf(buf, sizeof buf, "pid %d\nhello\n", (int)getpid());
        ssize_t w = write(fd, buf, (size_t)k);
        (void)w;
    }
    close(fd);
}

static void *fake_game(void *p) {
    fake_run *r = p;
    int appear = atomic_load(&appear_ms);
    int killed_at = atomic_load(&kills);
    if (appear) {
        nap(appear);
        killed_at = atomic_load(&kills);
        atomic_store(&game_there, 1);
        atomic_store(&spawning, 0);
    }
    nap(r->run_ms);
    if (atomic_load(&kills) != killed_at) {   /* its process killed */
        free(r);
        return NULL;
    }
    if (r->says && r->line[0]) say_hello(r->line);
    FILE *f = fopen(r->log, "a");
    if (f) {
        fprintf(f, "answer %s\n", r->word);
        fclose(f);
    }
    char part[600];
    snprintf(part, sizeof part, "%s.part", r->end);
    f = fopen(part, "w");
    if (f) {
        fprintf(f, "%d\n", r->code);
        fclose(f);
        rename(part, r->end);
    }
    /* The process after its run's end, its activity finishing */
    for (int t = 0; t < r->linger_ms && atomic_load(&game_there); t += 10) nap(10);
    if (!atomic_load(&stop_ignored)) atomic_store(&game_there, 0);
    free(r);
    return NULL;
}

int dxl_android_start_game(char *const argv[], char *const env[], const char *workdir, const char *log_path,
                           const char *end_path, const char *line, const char *mode, dxl_err *err) {
    (void)env; (void)workdir; (void)mode; (void)err;
    if (atomic_load(&appear_ms)) {
        if (atomic_load(&game_there) || atomic_exchange(&spawning, 1)) atomic_fetch_add(&collisions, 1);
    } else if (atomic_exchange(&game_there, 1)) {
        atomic_fetch_add(&collisions, 1);
    }
    atomic_fetch_add(&starts, 1);
    pthread_mutex_lock(&names_lock);
    if (named < 16) snprintf(names[named++], sizeof names[0], "%s", end_path);
    pthread_mutex_unlock(&names_lock);
    fake_run *r = calloc(1, sizeof *r);
    snprintf(r->log, sizeof r->log, "%s", log_path);
    snprintf(r->end, sizeof r->end, "%s", end_path);
    snprintf(r->word, sizeof r->word, "%s", argv[1] ? argv[1] : "");
    snprintf(r->line, sizeof r->line, "%s", line ? line : "");
    r->says = atomic_load(&line_says);
    r->code = atomic_load(&end_code);
    r->run_ms = 150;
    r->linger_ms = 100;
    pthread_t t;
    pthread_create(&t, NULL, fake_game, r);
    pthread_detach(t);
    return 0;
}

void dxl_android_stop_game(void) {
    if (!atomic_load(&game_there)) return;   /* none yet, or gone: nothing killed */
    atomic_fetch_add(&kills, 1);
    atomic_store(&stop_ignored, 0);
    atomic_store(&game_there, 0);
}

int dxl_android_game_process_running(void) { return atomic_load(&game_there); }

char *dxl_android_cache_dir(void) { return dxl_xstrdup(cache); }

/* The files in a folder, "." and ".." not counted. */
static int files_in(const char *dir) {
    DIR *d = opendir(dir);
    if (!d) return -1;
    int n = 0;
    struct dirent *e;
    while ((e = readdir(d)))
        if (strcmp(e->d_name, ".") && strcmp(e->d_name, "..")) n++;
    closedir(d);
    return n;
}

static void reset(void) {
    atomic_store(&game_there, 0);
    atomic_store(&collisions, 0);
    atomic_store(&starts, 0);
    atomic_store(&stop_ignored, 0);
    atomic_store(&appear_ms, 0);
    atomic_store(&spawning, 0);
    atomic_store(&line_says, 0);
    atomic_store(&end_code, 0);
    named = 0;
}

typedef struct {
    char word[32];
    const atomic_int *stop;
    char out[256];
    int rc, status;
} capture_job;

static void *capture_main(void *p) {
    capture_job *j = p;
    char *argv[] = { "DXEngine", j->word, NULL };
    dxl_err e;
    j->rc = dxl_run_capture_until(argv, 5000, j->stop, j->out, sizeof j->out, NULL, 0, &j->status, &e);
    return NULL;
}

/* Short runs from four threads at once -- the probe, two audits, a
 * --version: one after another in ":game", each its own answer from files
 * of its own, none left after. */
static void test_captures_one_at_a_time(void) {
    reset();
    capture_job jobs[4];
    pthread_t t[4];
    for (int i = 0; i < 4; i++) {
        memset(&jobs[i], 0, sizeof jobs[i]);
        snprintf(jobs[i].word, sizeof jobs[i].word, "--run%d", i);
        pthread_create(&t[i], NULL, capture_main, &jobs[i]);
    }
    for (int i = 0; i < 4; i++) pthread_join(t[i], NULL);
    for (int i = 0; i < 4; i++) {
        char want[64];
        snprintf(want, sizeof want, "answer %.31s\n", jobs[i].word);
        CHECK_INT(jobs[i].rc, 0);
        CHECK_INT(jobs[i].status, 0);
        CHECK_STR(jobs[i].out, want);
    }
    CHECK_INT(atomic_load(&starts), 4);
    CHECK_INT(atomic_load(&collisions), 0);
    for (int i = 0; i < named; i++)
        for (int k = i + 1; k < named; k++) CHECK(strcmp(names[i], names[k]) != 0);
    CHECK_INT(files_in(cache), 0);
}

/* A run waiting for another's end, given up at its stop: no start. */
static void test_capture_waiting_stopped(void) {
    reset();
    capture_job first = { .word = "--first" }, second = { .word = "--second" };
    atomic_int stop;
    atomic_init(&stop, 0);
    second.stop = &stop;
    pthread_t a, b;
    pthread_create(&a, NULL, capture_main, &first);
    nap(30);
    pthread_create(&b, NULL, capture_main, &second);
    nap(30);
    atomic_store(&stop, 1);
    pthread_join(b, NULL);
    CHECK_INT(second.rc, DXL_RUN_STOPPED);
    pthread_join(a, NULL);
    CHECK_INT(first.rc, 0);
    CHECK_INT(atomic_load(&starts), 1);
    CHECK_INT(files_in(cache), 0);
}

typedef struct {
    char log[512];
    int rc;
    long long started;
} game_job;

static long long ms_now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void *game_main(void *p) {
    game_job *j = p;
    char *argv[] = { "DXEngine", "--game", NULL };
    dxl_game g;
    dxl_err e;
    j->rc = dxl_game_start_argv(&g, argv, NULL, NULL, j->log, &e);
    j->started = ms_now();
    if (j->rc == 0) {
        nap(200);   /* the run's end file written by then */
        dxl_game_close(&g);
    }
    return NULL;
}

/* The game started while a probe runs waits for it and its process's end;
 * a short run after the game waits for the game's end; the game's end
 * file is taken away at its close. */
static void test_game_waits_for_capture(void) {
    reset();
    char *dir = dxl_xstrdup(scratch_dir("android-game"));
    game_job game;
    memset(&game, 0, sizeof game);
    char *log = scratch_path(dir, "last-run.log");
    snprintf(game.log, sizeof game.log, "%s", log);
    capture_job probe = { .word = "--probe" }, after = { .word = "--version" };
    pthread_t a, b, c;
    pthread_create(&a, NULL, capture_main, &probe);
    nap(30);
    pthread_create(&b, NULL, game_main, &game);
    nap(30);
    pthread_create(&c, NULL, capture_main, &after);
    pthread_join(a, NULL);
    pthread_join(b, NULL);
    pthread_join(c, NULL);
    CHECK_INT(probe.rc, 0);
    CHECK_STR(probe.out, "answer --probe\n");
    CHECK_INT(game.rc, 0);
    CHECK_INT(after.rc, 0);
    CHECK_STR(after.out, "answer --version\n");
    CHECK_INT(atomic_load(&starts), 3);
    CHECK_INT(atomic_load(&collisions), 0);
    CHECK_INT(files_in(cache), 0);
    CHECK_INT(files_in(dir), 1);   /* the log alone */
    free(log);
    dxl_fs_remove_tree(dir);
    free(dir);
}

/* A ":game" that stays after its run is stopped, the next run started
 * once it is gone. */
static void test_lingering_game_stopped(void) {
    reset();
    atomic_store(&game_there, 1);
    atomic_store(&stop_ignored, 1);
    capture_job j = { .word = "--version" };
    long long t0 = ms_now();
    capture_main(&j);
    CHECK_INT(j.rc, 0);
    CHECK_STR(j.out, "answer --version\n");
    CHECK(ms_now() - t0 >= 4500);
    CHECK_INT(atomic_load(&collisions), 0);
    atomic_store(&stop_ignored, 0);
    while (atomic_load(&game_there)) nap(10);
}

/* A run stopped right after its start, before its process has come -- a
 * mod's audit as Play closes the window -- and another started: the second
 * in a ":game" of its own, the first's files none, even late. */
static void test_stopped_before_its_process(void) {
    reset();
    atomic_store(&appear_ms, 300);
    atomic_int stop;
    atomic_init(&stop, 0);
    capture_job audit = { .word = "--audit-natives", .stop = &stop }, version = { .word = "--version" };
    pthread_t a;
    pthread_create(&a, NULL, capture_main, &audit);
    nap(30);
    atomic_store(&stop, 1);
    pthread_join(a, NULL);
    CHECK_INT(audit.rc, DXL_RUN_STOPPED);
    capture_main(&version);
    CHECK_INT(version.rc, 0);
    CHECK_STR(version.out, "answer --version\n");
    nap(600);   /* past when a process left running would write its files */
    CHECK_INT(atomic_load(&starts), 2);
    CHECK_INT(atomic_load(&collisions), 0);
    CHECK_INT(files_in(cache), 0);
    while (atomic_load(&game_there) || atomic_load(&spawning)) nap(10);
}

/* A game whose engine ends before it connects -- its words refused -- ends
 * as its end file comes, its status the file's, not when the wait for its
 * line gives up a minute later (bugs.md LPORT.33). */
static void test_game_ends_before_its_line(void) {
    reset();
    atomic_store(&end_code, 1);
    char *dir = dxl_xstrdup(scratch_dir("android-no-line"));
    char *log = scratch_path(dir, "last-run.log");
    char *argv[] = { "DXEngine", "--userdir=", NULL };
    dxl_game g;
    dxl_err e;
    long long t0 = ms_now();
    CHECK_INT(dxl_game_start_argv(&g, argv, NULL, NULL, log, &e), 0);
    int ev = 0, lines = 0;
    while (!(ev & DXL_GAME_ENDED) && ms_now() - t0 < 3000) {
        char *line = NULL;
        ev = dxl_game_wait(&g, NULL, 100, &line);
        if (ev & DXL_GAME_LINE) lines++;
        free(line);
    }
    CHECK(ev & DXL_GAME_ENDED);
    CHECK(ms_now() - t0 < 1000);
    CHECK_INT(lines, 0);
    CHECK_INT(g.status, 1);
    CHECK_INT(g.signal, 0);
    dxl_game_close(&g);
    CHECK_INT(atomic_load(&starts), 1);
    CHECK_INT(atomic_load(&collisions), 0);
    CHECK_INT(files_in(dir), 1);   /* the log alone */
    free(log);
    dxl_fs_remove_tree(dir);
    free(dir);
}

/* A game that connected, said its lines and ended before the launcher's
 * first wait: its lines read, then its end, the end file's status
 * (bugs.md LPORT.33). */
static void test_game_line_then_end(void) {
    reset();
    atomic_store(&line_says, 1);
    char *dir = dxl_xstrdup(scratch_dir("android-line-end"));
    char *log = scratch_path(dir, "last-run.log");
    char *argv[] = { "DXEngine", "--game", NULL };
    dxl_game g;
    dxl_err e;
    long long t0 = ms_now();
    CHECK_INT(dxl_game_start_argv(&g, argv, NULL, NULL, log, &e), 0);
    /* Its run over before the first wait: its end file there (the start
     * named it), its connection waiting to be taken */
    CHECK_INT(named, 1);
    while (!dxl_path_exists(names[0]) && ms_now() - t0 < 2000) nap(10);
    CHECK(dxl_path_exists(names[0]));
    int ended = 0, hello = 0, other = 0;
    while (!ended && ms_now() - t0 < 3000) {
        char *line = NULL;
        int ev = dxl_game_wait(&g, NULL, 100, &line);
        if (ev & DXL_GAME_LINE) {
            if (!strcmp(line, "hello")) hello++;
            else other++;
        }
        free(line);
        if (ev & DXL_GAME_ENDED) ended = 1;
    }
    CHECK_INT(hello, 1);
    CHECK_INT(other, 0);
    CHECK(ended);
    CHECK_INT(g.pid, (long)getpid());   /* its first line, its pid, taken */
    CHECK_INT(g.status, 0);
    CHECK_INT(g.signal, 0);
    dxl_game_close(&g);
    CHECK_INT(atomic_load(&collisions), 0);
    CHECK_INT(files_in(dir), 1);   /* the log alone */
    free(log);
    while (atomic_load(&game_there)) nap(10);
    dxl_fs_remove_tree(dir);
    free(dir);
}

TEST_MAIN_BEGIN
    cache = dxl_xstrdup(scratch_dir("android-cache"));
    RUN(test_captures_one_at_a_time);
    RUN(test_capture_waiting_stopped);
    RUN(test_game_waits_for_capture);
    RUN(test_lingering_game_stopped);
    RUN(test_stopped_before_its_process);
    RUN(test_game_ends_before_its_line);
    RUN(test_game_line_then_end);
    dxl_fs_remove_tree(cache);
    free(cache);
TEST_MAIN_END
