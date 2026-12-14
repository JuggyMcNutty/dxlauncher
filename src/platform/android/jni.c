/* The launcher's calls into DXLauncherActivity (platform/android/jni.h),
 * through SDL3's JNI environment for this thread and its activity: each a
 * static method of the activity's class, which does what needs Android's
 * Java (an intent, the app's folders, a permission).
 */
#define _GNU_SOURCE
#include "platform/android/jni.h"
#include "core/paths.h"
#include "core/log.h"

#include <SDL3/SDL_system.h>
#include <jni.h>
#include <stdlib.h>
#include <string.h>

#define ACTIVITY "io/github/juggymcnutty/dx/DXLauncherActivity"

/* The thread's environment and the activity's class; NULL where SDL has
 * none (not on SDL's thread or one attached). */
static JNIEnv *env_and_class(jclass *cls) {
    JNIEnv *env = (JNIEnv *)SDL_GetAndroidJNIEnv();
    if (!env) return NULL;
    jobject activity = (jobject)SDL_GetAndroidActivity();
    if (!activity) return NULL;
    *cls = (*env)->GetObjectClass(env, activity);
    (*env)->DeleteLocalRef(env, activity);
    if (!*cls) return NULL;
    return env;
}

static jobjectArray string_array(JNIEnv *env, char *const words[], size_t from) {
    size_t n = 0;
    while (words && words[from + n]) n++;
    jclass str = (*env)->FindClass(env, "java/lang/String");
    jobjectArray a = (*env)->NewObjectArray(env, (jsize)n, str, NULL);
    for (size_t i = 0; i < n; i++) {
        jstring s = (*env)->NewStringUTF(env, words[from + i]);
        (*env)->SetObjectArrayElement(env, a, (jsize)i, s);
        (*env)->DeleteLocalRef(env, s);
    }
    (*env)->DeleteLocalRef(env, str);
    return a;
}

static jstring jstr(JNIEnv *env, const char *s) { return s ? (*env)->NewStringUTF(env, s) : NULL; }

/* A Java string as a malloc'd C one, the local reference let go. */
static char *cstr(JNIEnv *env, jstring s) {
    if (!s) return NULL;
    const char *u = (*env)->GetStringUTFChars(env, s, NULL);
    char *out = u ? dxl_xstrdup(u) : NULL;
    if (u) (*env)->ReleaseStringUTFChars(env, s, u);
    (*env)->DeleteLocalRef(env, s);
    return out;
}

/* A Java exception taken and its text the error; 1 where there was one. */
static int failed(JNIEnv *env, dxl_err *err, const char *what) {
    if (!(*env)->ExceptionCheck(env)) return 0;
    jthrowable t = (*env)->ExceptionOccurred(env);
    (*env)->ExceptionClear(env);
    char *why = NULL;
    if (t) {
        jclass c = (*env)->GetObjectClass(env, t);
        jmethodID m = (*env)->GetMethodID(env, c, "toString", "()Ljava/lang/String;");
        if (m) why = cstr(env, (jstring)(*env)->CallObjectMethod(env, t, m));
        (*env)->ExceptionClear(env);
        (*env)->DeleteLocalRef(env, c);
        (*env)->DeleteLocalRef(env, t);
    }
    if (err) dxl_err_set(err, "%s: %s", what, why ? why : "a Java exception");
    free(why);
    return 1;
}

int dxl_android_start_game(char *const argv[], char *const env_changes[], const char *workdir, const char *log_path,
                           const char *end_path, const char *line, const char *mode, dxl_err *err) {
    jclass cls;
    JNIEnv *env = env_and_class(&cls);
    if (!env) {
        dxl_err_set(err, "no activity to start the game from");
        return -1;
    }
    jmethodID m = (*env)->GetStaticMethodID(env, cls, "startGame",
        "([Ljava/lang/String;[Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;"
        "Ljava/lang/String;Ljava/lang/String;)V");
    if (!m) {
        failed(env, err, "DXLauncherActivity.startGame");
        (*env)->DeleteLocalRef(env, cls);
        return -1;
    }
    jobjectArray a = string_array(env, argv, 1);
    jobjectArray e = string_array(env, env_changes, 0);
    jstring w = jstr(env, workdir), l = jstr(env, log_path), en = jstr(env, end_path), ln = jstr(env, line),
            md = jstr(env, mode);
    (*env)->CallStaticVoidMethod(env, cls, m, a, e, w, l, en, ln, md);
    int rc = failed(env, err, "the game's start") ? -1 : 0;
    (*env)->DeleteLocalRef(env, a);
    (*env)->DeleteLocalRef(env, e);
    if (w) (*env)->DeleteLocalRef(env, w);
    if (l) (*env)->DeleteLocalRef(env, l);
    if (en) (*env)->DeleteLocalRef(env, en);
    if (ln) (*env)->DeleteLocalRef(env, ln);
    if (md) (*env)->DeleteLocalRef(env, md);
    (*env)->DeleteLocalRef(env, cls);
    return rc;
}

static void call_void(const char *name) {
    jclass cls;
    JNIEnv *env = env_and_class(&cls);
    if (!env) return;
    jmethodID m = (*env)->GetStaticMethodID(env, cls, name, "()V");
    if (m) (*env)->CallStaticVoidMethod(env, cls, m);
    failed(env, NULL, name);
    (*env)->DeleteLocalRef(env, cls);
}

static char *call_string(const char *name) {
    jclass cls;
    JNIEnv *env = env_and_class(&cls);
    if (!env) return NULL;
    char *out = NULL;
    jmethodID m = (*env)->GetStaticMethodID(env, cls, name, "()Ljava/lang/String;");
    if (m) out = cstr(env, (jstring)(*env)->CallStaticObjectMethod(env, cls, m));
    if (failed(env, NULL, name)) {
        free(out);
        out = NULL;
    }
    (*env)->DeleteLocalRef(env, cls);
    return out;
}

void dxl_android_stop_game(void) { call_void("stopGame"); }

int dxl_android_game_process_running(void) {
    jclass cls;
    JNIEnv *env = env_and_class(&cls);
    if (!env) return 0;
    jboolean yes = JNI_FALSE;
    jmethodID m = (*env)->GetStaticMethodID(env, cls, "gameRunning", "()Z");
    if (m) yes = (*env)->CallStaticBooleanMethod(env, cls, m);
    failed(env, NULL, "gameRunning");
    (*env)->DeleteLocalRef(env, cls);
    return yes == JNI_TRUE;
}

char *dxl_android_files_dir(void) {
    char *d = call_string("filesDir");
    return d ? d : dxl_xstrdup("/data/local/tmp");
}

char *dxl_android_cache_dir(void) {
    char *d = call_string("cacheDir");
    return d ? d : dxl_xstrdup("/data/local/tmp");
}

int dxl_android_all_files(void) {
    jclass cls;
    JNIEnv *env = env_and_class(&cls);
    if (!env) {
        static int told;
        if (!told++) dxl_log("all-files access: no activity to ask");
        return 0;
    }
    jboolean yes = JNI_FALSE;
    jmethodID m = (*env)->GetStaticMethodID(env, cls, "allFiles", "()Z");
    if (m) yes = (*env)->CallStaticBooleanMethod(env, cls, m);
    dxl_err e = { "" };
    if (failed(env, &e, "allFiles")) dxl_log("%s", dxl_err_msg(&e));
    static int said = -1;
    if (said != (yes == JNI_TRUE)) {
        said = yes == JNI_TRUE;
        dxl_log("all-files access: %s%s", said ? "granted" : "not granted", m ? "" : " (no allFiles method)");
    }
    (*env)->DeleteLocalRef(env, cls);
    return yes == JNI_TRUE;
}

void dxl_android_ask_all_files(void) { call_void("askAllFiles"); }
