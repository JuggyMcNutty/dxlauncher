/* Android's processes: the engine is no program to run but the app's own
 * activity in a second process of it, DXActivity in ":game" (the port's
 * apk/java), which the launcher's activity starts by an intent
 * (android/jni.c, DXLauncherActivity.startGame) and is left under while
 * the game runs. A game that dies leaves the launcher standing, as a
 * child's crash does on the desktop.
 *
 * The line both ways is a local socket of an abstract name made for the
 * start (no file): the launcher listens before the start and the intent
 * names it to the engine (DXL_LAUNCHER_SOCKET), which connects (DXEngine's
 * LauncherLine, Android's); only a peer of the app's own uid is taken. The
 * engine's first line is its process's id ("pid <n>", taken here), so
 * that the game can be killed; its stdout and stderr go to the log the
 * request names, its exit code to an end file (DXL_LAUNCHER_END) as it
 * ends. The end is the line closed with the end file written, or the end
 * file with no line, an engine that ended before it connected; the line
 * closed with none, or the process gone with none, a crash. Android keeps
 * a finished app's process cached, so its being there says nothing.
 *
 * A short run of the engine (--version, --audit-natives) or of the GPU
 * probe is the same start with its words and no line, its stdout to a
 * capture file read back at its end (dxl_run_capture_until).
 *
 * One run in ":game" at a time: the probe's thread, a mod's audit, the
 * engine's --version and the game share one lock, held from the start to
 * the end (a game's to dxl_game_close), and a start waits under it for the
 * last run's process to be gone. SDL's activity started again in a live
 * process, one finishing its run among them, exits it, the run there with
 * it (SDL3's SDLActivity.onCreate). Each start's files are named for it and
 * taken away after it.
 */
#define _GNU_SOURCE
#include "platform/process.h"
#include "platform/android/jni.h"
#include "platform/posix/internal.h"
#include "platform/fs.h"
#include "core/paths.h"
#include "core/log.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

struct dxl_game_os {
    int   listen_fd;      /* the abstract socket the engine connects to, or -1 */
    int   channel;        /* the line once connected, or -1 */
    char *end_path;       /* where the engine writes its exit code */
    long long started;    /* when, by the monotonic clock, in ms */
    int   had_line;       /* the engine connected once */
};

/* How long a start may take to connect before it is taken as failed. */
#define CONNECT_MS 60000

static long long now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (long long)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

/* An id of its own for each start, for its socket and its files: this
 * process's id, a count, the clock. */
static void start_id(char *buf, size_t size) {
    static atomic_uint count;
    snprintf(buf, size, "%d.%u.%lld", (int)getpid(), atomic_fetch_add(&count, 1) + 1, now_ms());
}

/* The one run in ":game": held from a start to its end. */
static pthread_mutex_t game_lock = PTHREAD_MUTEX_INITIALIZER;

/* How long a start waits for the run before's process to be gone. */
#define GONE_MS 5000

/* How long a run given up waits for its ":game" to come: the start is an
 * intent the UI thread posts, the process started after it. */
#define APPEAR_MS 5000

static void nap_ms(long ms) {
    struct timespec t = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&t, NULL);
}

/* The lock taken, waited for as long as another run holds it, given up at
 * *stop (NULL: never): 0, or DXL_RUN_STOPPED. Said once where it waits. */
static int game_lock_take(const char *what, const atomic_int *stop) {
    if (pthread_mutex_trylock(&game_lock) == 0) return 0;
    dxl_log("%s waits for the run in :game to end", what);
    while (pthread_mutex_trylock(&game_lock) != 0) {
        if (stop && atomic_load(stop)) return DXL_RUN_STOPPED;
        nap_ms(50);
    }
    return 0;
}

/* With the lock held: ":game" gone, the run before's process with its end
 * (DXActivity exits it). One still there after GONE_MS runs nothing of the
 * launcher's, the lock being free: stopped, and waited for as long again;
 * else -1 with the reason, nothing started. */
static int game_process_gone(dxl_err *err) {
    long long deadline = now_ms() + GONE_MS;
    int stopped = 0;
    while (dxl_android_game_process_running()) {
        if (now_ms() > deadline && !stopped) {
            dxl_log(":game still there %d s after its run: stopped", GONE_MS / 1000);
            dxl_android_stop_game();
            stopped = 1;
            deadline = now_ms() + GONE_MS;
        } else if (now_ms() > deadline) {
            dxl_err_set(err, "the run before is still in :game after %d s", 2 * GONE_MS / 1000);
            return -1;
        }
        nap_ms(50);
    }
    return 0;
}

/* An end file and the part it is written as, taken away. */
static void remove_end(const char *end) {
    char part[4096];
    snprintf(part, sizeof part, "%s.part", end);
    remove(part);
    remove(end);
}

/* A listening socket of the abstract name; -1 with the reason. */
static int listen_on(const char *name, dxl_err *err) {
    int fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
    if (fd < 0) {
        dxl_err_set(err, "socket: %s", strerror(errno));
        return -1;
    }
    struct sockaddr_un a = { .sun_family = AF_UNIX };
    size_t n = strlen(name);
    if (n + 1 > sizeof a.sun_path) n = sizeof a.sun_path - 1;
    memcpy(a.sun_path + 1, name, n);   /* sun_path[0] '\0': the abstract namespace */
    socklen_t len = (socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + n);
    if (bind(fd, (struct sockaddr *)&a, len) != 0 || listen(fd, 1) != 0) {
        dxl_err_set(err, "the launcher's line %s: %s", name, strerror(errno));
        close(fd);
        return -1;
    }
    return fd;
}

/* A file for the run beside the log, or in the app's cache: named for it. */
static char *run_file(const char *log_path, const char *leaf) {
    char *dir = log_path ? dxl_path_dirname(log_path) : dxl_android_cache_dir();
    char *p = dxl_path_join(dir, leaf);
    free(dir);
    return p;
}

/* The end file's code, or -1 when there is none. */
static int read_end(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    int code = -1;
    if (fscanf(f, "%d", &code) != 1) code = -1;
    fclose(f);
    return code;
}

/* A short run given up, the lock still held: the start only posted to the
 * UI thread, so its ":game" may come after the stop, which would find none
 * to stop, and a next start's DXActivity would land in it. Waited for, at
 * most APPEAR_MS, until it is there or its run has ended, then stopped and
 * waited for until it is gone, writing nothing more. */
static void run_given_up(const char *end) {
    long long deadline = now_ms() + APPEAR_MS;
    while (!dxl_android_game_process_running() && read_end(end) < 0) {
        if (now_ms() > deadline) {
            dxl_log("the run given up: no :game %d s after its start", APPEAR_MS / 1000);
            break;
        }
        nap_ms(20);
    }
    dxl_android_stop_game();
    dxl_err gone;
    if (game_process_gone(&gone) != 0) dxl_log("the run given up: %s", dxl_err_msg(&gone));
}

int dxl_game_start_marked(dxl_game *g, char *const argv[], char *const env[], const char *workdir,
                          const char *log_path, dxl_instance *inst, dxl_err *err) {
    (void)inst;   /* the mark is the launcher's own here: one app, one task */
    memset(g, 0, sizeof *g);
    game_lock_take("the game", NULL);
    if (game_process_gone(err) != 0) {
        pthread_mutex_unlock(&game_lock);
        return -1;
    }
    char id[64], name[96], leaf[96];
    start_id(id, sizeof id);
    snprintf(name, sizeof name, "io.github.juggymcnutty.dx.line.%s", id);
    snprintf(leaf, sizeof leaf, "game-%s.end", id);
    int lfd = listen_on(name, err);
    if (lfd < 0) {
        pthread_mutex_unlock(&game_lock);
        return -1;
    }
    char *end = run_file(log_path, leaf);
    remove_end(end);
    if (dxl_android_start_game(argv, env, workdir, log_path, end, name, NULL, err) != 0) {
        close(lfd);
        free(end);
        pthread_mutex_unlock(&game_lock);
        return -1;
    }
    g->os = dxl_xmalloc(sizeof *g->os);
    g->os->listen_fd = lfd;
    g->os->channel = -1;
    g->os->end_path = end;
    g->os->started = now_ms();
    g->os->had_line = 0;
    g->pid = 0;
    return 0;
}

int dxl_game_start_argv(dxl_game *g, char *const argv[], char *const env[], const char *workdir,
                        const char *log_path, dxl_err *err) {
    return dxl_game_start_marked(g, argv, env, workdir, log_path, NULL, err);
}

void dxl_game_close(dxl_game *g) {
    free(g->pending);
    g->pending = NULL;
    g->pending_len = g->pending_cap = 0;
    if (!g->os) return;
    if (g->os->channel >= 0) close(g->os->channel);
    if (g->os->listen_fd >= 0) close(g->os->listen_fd);
    if (!g->os->had_line) run_given_up(g->os->end_path);
    remove_end(g->os->end_path);
    free(g->os->end_path);
    free(g->os);
    g->os = NULL;
    pthread_mutex_unlock(&game_lock);
}

/* The engine's connection taken, its uid the app's own. */
static void take_connection(dxl_game *g) {
    int fd = accept4(g->os->listen_fd, NULL, NULL, SOCK_CLOEXEC | SOCK_NONBLOCK);
    if (fd < 0) return;
    struct ucred cred;
    socklen_t len = sizeof cred;
    if (getsockopt(fd, SOL_SOCKET, SO_PEERCRED, &cred, &len) != 0 || cred.uid != getuid()) {
        close(fd);
        return;
    }
    close(g->os->listen_fd);
    g->os->listen_fd = -1;
    g->os->channel = fd;
    g->os->had_line = 1;
}

/* A connection waiting on the listening socket taken now, with no wait:
 * whether the engine has connected. */
static int connected_now(dxl_game *g) {
    if (g->os->listen_fd >= 0) {
        struct pollfd p = { .fd = g->os->listen_fd, .events = POLLIN };
        if (poll(&p, 1, 0) > 0 && (p.revents & POLLIN)) take_connection(g);
    }
    return g->os->had_line;
}

/* The game ended: its status from the end file, or a crash's. */
static void ended(dxl_game *g) {
    g->ended = 1;
    int code = read_end(g->os->end_path);
    if (code >= 0) {
        g->status = code;
        g->signal = 0;
    } else {
        g->status = 128 + SIGKILL;
        g->signal = SIGKILL;
    }
}

#define LINE_MOST (1 << 20)

static int take_line(dxl_game *g, char **line) {
    for (;;) {
        char *nl = g->pending_len ? memchr(g->pending, '\n', g->pending_len) : NULL;
        size_t used;
        if (nl) {
            used = (size_t)(nl - g->pending) + 1;
        } else if (g->pending_len >= LINE_MOST) {
            used = g->pending_len;
            nl = g->pending + used;
        } else {
            return 0;
        }
        size_t n = (size_t)(nl - g->pending);
        if (n && g->pending[n - 1] == '\r') n--;
        char *out = dxl_xmalloc(n + 1);
        memcpy(out, g->pending, n);
        out[n] = '\0';
        memmove(g->pending, g->pending + used, g->pending_len - used);
        g->pending_len -= used;
        /* The engine's process, for a kill: Android's own line, not the
         * launcher's to pass on */
        if (!strncmp(out, "pid ", 4)) {
            g->pid = strtol(out + 4, NULL, 10);
            free(out);
            continue;
        }
        *line = out;
        return 1;
    }
}

int dxl_game_wait(dxl_game *g, dxl_instance *inst, int ms, char **line) {
    *line = NULL;
    if (g->ended) return DXL_GAME_ENDED;
    if (take_line(g, line)) return DXL_GAME_LINE;
    int extra_fd = dxl_instance_fd(inst);
    struct pollfd p[3];
    int n = 0, lis = -1, chan = -1, extra = -1;
    if (g->os->listen_fd >= 0) { p[n].fd = g->os->listen_fd; p[n].events = POLLIN; lis = n++; }
    if (g->os->channel >= 0)   { p[n].fd = g->os->channel;   p[n].events = POLLIN; chan = n++; }
    if (extra_fd >= 0)         { p[n].fd = extra_fd;         p[n].events = POLLIN; extra = n++; }
    int r = poll(p, (nfds_t)n, ms);
    int seen = 0;
    if (r > 0 && lis >= 0 && (p[lis].revents & POLLIN)) take_connection(g);
    if (r > 0 && chan >= 0 && (p[chan].revents & (POLLIN | POLLHUP | POLLERR))) {
        if (g->pending_len == g->pending_cap) {
            g->pending_cap = g->pending_cap ? g->pending_cap * 2 : 1024;
            g->pending = dxl_xrealloc(g->pending, g->pending_cap);
        }
        ssize_t got = read(g->os->channel, g->pending + g->pending_len, g->pending_cap - g->pending_len);
        if (got > 0) {
            g->pending_len += (size_t)got;
        } else if (got == 0 || (errno != EAGAIN && errno != EINTR)) {
            close(g->os->channel);   /* the engine's end is gone: it ended, or died */
            g->os->channel = -1;
        }
        if (take_line(g, line)) seen |= DXL_GAME_LINE;
    }
    if (r > 0 && extra >= 0 && (p[extra].revents & POLLIN)) seen |= DXL_GAME_EXTRA;
    if (!seen) {
        /* The line gone after it was there: the game's end, the end file
         * saying how. Before the line, the end file there: an engine that
         * ended before it connected (its words refused) -- unless its
         * connection waits to be taken, made before its end was written:
         * its lines are read first, the line's close its end. Never
         * connected in time: a start that failed. A pid gone with the line
         * still open: killed with no close seen. */
        if (g->os->had_line && g->os->channel < 0) {
            ended(g);
        } else if (!g->os->had_line && read_end(g->os->end_path) >= 0 && !connected_now(g)) {
            ended(g);
        } else if (!g->os->had_line && now_ms() - g->os->started > CONNECT_MS) {
            ended(g);
        } else if (g->pid > 0 && kill((pid_t)g->pid, 0) != 0 && errno == ESRCH) {
            ended(g);
        }
        if (g->ended) seen |= DXL_GAME_ENDED;
    }
    return seen;
}

void dxl_game_send(dxl_game *g, const char *line) {
    if (!g->os || g->os->channel < 0 || !line) return;
    size_t n = strlen(line);
    char *buf = dxl_xmalloc(n + 2);
    memcpy(buf, line, n);
    buf[n] = '\n';
    ssize_t w = send(g->os->channel, buf, n + 1, MSG_NOSIGNAL | MSG_DONTWAIT);
    (void)w;
    free(buf);
}

/* As closing it does: the engine's SIGTERM, which quits it with its inis
 * written (DXEngine's InstallStopSignal); the app's own uid may signal its
 * own process. */
void dxl_game_stop(dxl_game *g) {
    if (!g->ended && g->pid > 0) kill((pid_t)g->pid, SIGTERM);
}

void dxl_game_kill(dxl_game *g) {
    if (!g->ended && g->pid > 0) kill((pid_t)g->pid, SIGKILL);
}

int dxl_game_clean(const dxl_game *g) { return g->ended && g->status == 0; }

/* No desktop: nothing to open a page or a folder with (the window offers
 * none, android/README). */
int dxl_open_url(const char *url) {
    (void)url;
    return -1;
}

int dxl_open_path(const char *path) {
    (void)path;
    return -1;
}

int dxl_run_capture(char *const argv[], int timeout_ms, char *out, size_t size, char *errs, size_t errs_size,
                    int *status, dxl_err *err) {
    return dxl_run_capture_until(argv, timeout_ms, NULL, out, size, errs, errs_size, status, err);
}

/* A file's text onto buf, cut at size, NUL-terminated. */
static void slurp(const char *path, char *buf, size_t size) {
    if (!buf || !size) return;
    buf[0] = '\0';
    FILE *f = fopen(path, "rb");
    if (!f) return;
    size_t n = fread(buf, 1, size - 1, f);
    buf[n] = '\0';
    fclose(f);
}

/* The engine run with these words in ":game", its stdout and stderr to a
 * capture file, its code to an end file, waited for at most timeout_ms or
 * until *stop. argv[0] names what: the engine (its own words after), or
 * dxl-cli (its --probe: the GPU probe, run in ":game" too, android/jni.c). */
int dxl_run_capture_until(char *const argv[], int timeout_ms, const atomic_int *stop, char *out, size_t size,
                          char *errs, size_t errs_size, int *status, dxl_err *err) {
    if (size) out[0] = '\0';
    if (errs && errs_size) errs[0] = '\0';
    if (game_lock_take(argv[0], stop) != 0) {
        dxl_err_set(err, "%s stopped", argv[0]);
        if (status) *status = 128 + SIGKILL;
        return DXL_RUN_STOPPED;
    }
    if (game_process_gone(err) != 0) {
        pthread_mutex_unlock(&game_lock);
        if (status) *status = 127;
        return -1;
    }
    char id[64], leaf[96];
    start_id(id, sizeof id);
    snprintf(leaf, sizeof leaf, "capture-%s.txt", id);
    char *capture = run_file(NULL, leaf);
    snprintf(leaf, sizeof leaf, "capture-%s.end", id);
    char *end = run_file(NULL, leaf);
    remove(capture);
    remove_end(end);
    if (dxl_android_start_game(argv, NULL, NULL, capture, end, NULL, "capture", err) != 0) {
        free(capture);
        free(end);
        pthread_mutex_unlock(&game_lock);
        if (status) *status = 127;
        return -1;
    }
    long long deadline = now_ms() + timeout_ms;
    int rc = 0, code = -1;
    for (;;) {
        code = read_end(end);
        if (code >= 0) break;
        if (stop && atomic_load(stop)) {
            rc = DXL_RUN_STOPPED;
            break;
        }
        if (now_ms() > deadline) {
            rc = DXL_RUN_TIMED_OUT;
            break;
        }
        nap_ms(50);
    }
    slurp(capture, out, size);
    if (rc != 0) {
        run_given_up(end);
        dxl_err_set(err, "%s %s", argv[0], rc == DXL_RUN_STOPPED ? "stopped" : "gave no answer in time");
    }
    if (status) *status = code >= 0 ? code : 128 + SIGKILL;
    remove(capture);
    remove_end(end);
    free(capture);
    free(end);
    pthread_mutex_unlock(&game_lock);
    return rc;
}
