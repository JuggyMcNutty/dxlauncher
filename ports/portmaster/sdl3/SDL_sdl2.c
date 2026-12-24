/* SPDX-License-Identifier: Zlib
 *
 * This port's SDL3 on the device's own SDL2: its video driver and its joystick
 * driver, built into SDL3 as its private ones (sdl3.cmake).
 *
 * PortMaster's firmwares each put a picture on the panel in their own way --
 * KMSDRM, a Wayland compositor, fb0 under a Mali's or a PowerVR's EGL, a panel
 * lying on its side -- and each patches its SDL2 for it: the library every port
 * is to use, and the one DXEngine links. So the launcher asks that SDL2
 * (libSDL2-2.0.so.0, opened as it starts) for its window, its OpenGL ES and
 * its pads: where the game has a window, the launcher has one.
 *
 * The pads with it, for a firmware's SDL2 may number a pad's buttons its own
 * way (muOS's goes by key code, the volume keys first), and the mapping
 * PortMaster gives, SDL_GAMECONTROLLERCONFIG, is by that SDL2's numbers.
 *
 * SDL2's types and values are written out here, its headers and SDL3's having
 * the same names for different things; its ABI is fixed. */
#include "SDL_internal.h"

#if defined(SDL_VIDEO_DRIVER_PRIVATE) && defined(SDL_JOYSTICK_PRIVATE)

#include "events/SDL_events_c.h"
#include "events/SDL_keyboard_c.h"
#include "events/SDL_mouse_c.h"
#include "events/SDL_windowevents_c.h"
#include "joystick/SDL_joystick_c.h"
#include "joystick/SDL_sysjoystick.h"
#include "video/SDL_sysvideo.h"

#define S2_LIBRARY "libSDL2-2.0.so.0"

#define S2_INIT_VIDEO    0x00000020u
#define S2_INIT_JOYSTICK 0x00000200u

#define S2_WINDOWPOS_UNDEFINED 0x1FFF0000

#define S2_WINDOW_OPENGL             0x00000002u
#define S2_WINDOW_SHOWN              0x00000004u
#define S2_WINDOW_BORDERLESS         0x00000010u
#define S2_WINDOW_FULLSCREEN_DESKTOP 0x00001001u
#define S2_WINDOW_ALLOW_HIGHDPI      0x00002000u

// SDL_GLattr: SDL3's list is another from CONTEXT_FLAGS on.
#define S2_GL_RED_SIZE              0
#define S2_GL_GREEN_SIZE            1
#define S2_GL_BLUE_SIZE             2
#define S2_GL_ALPHA_SIZE            3
#define S2_GL_DEPTH_SIZE            6
#define S2_GL_STENCIL_SIZE          7
#define S2_GL_CONTEXT_MAJOR_VERSION 17
#define S2_GL_CONTEXT_MINOR_VERSION 18
#define S2_GL_CONTEXT_PROFILE_MASK  21

#define S2_QUIT            0x100
#define S2_WINDOWEVENT     0x200
#define S2_KEYDOWN         0x300
#define S2_KEYUP           0x301
#define S2_TEXTINPUT       0x303
#define S2_MOUSEMOTION     0x400
#define S2_MOUSEBUTTONDOWN 0x401
#define S2_MOUSEBUTTONUP   0x402
#define S2_MOUSEWHEEL      0x403

#define S2_WINDOWEVENT_EXPOSED      3
#define S2_WINDOWEVENT_SIZE_CHANGED 6
#define S2_WINDOWEVENT_CLOSE        14

typedef struct S2_DisplayMode
{
    Uint32 format;
    int w, h;
    int refresh_rate;
    void *driverdata;
} S2_DisplayMode;

typedef union S2_Event
{
    Uint32 type;
    struct { Uint32 type, timestamp, windowID; Uint8 event, pad[3]; Sint32 data1, data2; } window;
    struct { Uint32 type, timestamp, windowID; Uint8 state, repeat, pad[2]; Sint32 scancode; } key;
    struct { Uint32 type, timestamp, windowID; char text[32]; } text;
    struct { Uint32 type, timestamp, windowID, which, state; Sint32 x, y; } motion;
    struct { Uint32 type, timestamp, windowID, which; Uint8 button, state, clicks, pad; Sint32 x, y; } button;
    struct { Uint32 type, timestamp, windowID, which; Sint32 x, y; } wheel;
    Uint8 room[128]; // SDL2's is 56 bytes
} S2_Event;

// What is asked of it, all of it in SDL2 2.0.9 and since
#define S2_FUNCS(F)                                                                     \
    F(int, InitSubSystem, (Uint32 flags))                                               \
    F(void, QuitSubSystem, (Uint32 flags))                                              \
    F(const char *, GetError, (void))                                                   \
    F(int, SetHint, (const char *name, const char *value))                              \
    F(void, free, (void *mem))                                                          \
    F(const char *, GetCurrentVideoDriver, (void))                                      \
    F(int, GetDesktopDisplayMode, (int display, S2_DisplayMode *mode))                  \
    F(void *, CreateWindow, (const char *title, int x, int y, int w, int h, Uint32 flags)) \
    F(void, DestroyWindow, (void *window))                                              \
    F(void, GetWindowSize, (void *window, int *w, int *h))                              \
    F(int, ShowCursor, (int toggle))                                                    \
    F(int, PollEvent, (S2_Event *event))                                                \
    F(int, GL_SetAttribute, (int attr, int value))                                      \
    F(void *, GL_CreateContext, (void *window))                                         \
    F(void, GL_DeleteContext, (void *context))                                          \
    F(int, GL_MakeCurrent, (void *window, void *context))                               \
    F(void, GL_SwapWindow, (void *window))                                              \
    F(int, GL_SetSwapInterval, (int interval))                                          \
    F(int, GL_GetSwapInterval, (void))                                                  \
    F(void *, GL_GetProcAddress, (const char *proc))                                    \
    F(void, GL_GetDrawableSize, (void *window, int *w, int *h))                         \
    F(int, NumJoysticks, (void))                                                        \
    F(Sint32, JoystickGetDeviceInstanceID, (int index))                                 \
    F(const char *, JoystickNameForIndex, (int index))                                  \
    F(SDL_GUID, JoystickGetDeviceGUID, (int index))                                     \
    F(char *, GameControllerMappingForDeviceIndex, (int index))                         \
    F(void *, JoystickOpen, (int index))                                                \
    F(void, JoystickClose, (void *joystick))                                            \
    F(int, JoystickNumAxes, (void *joystick))                                           \
    F(int, JoystickNumButtons, (void *joystick))                                        \
    F(int, JoystickNumHats, (void *joystick))                                           \
    F(int, JoystickEventState, (int state))                                             \
    F(void, JoystickUpdate, (void))                                                     \
    F(Sint16, JoystickGetAxis, (void *joystick, int axis))                              \
    F(Uint8, JoystickGetButton, (void *joystick, int button))                           \
    F(Uint8, JoystickGetHat, (void *joystick, int hat))                                 \
    F(int, JoystickRumble, (void *joystick, Uint16 low, Uint16 high, Uint32 ms))

static struct
{
    bool loaded;
#define F(ret, name, args) ret (*name) args;
    S2_FUNCS(F)
#undef F
} s2;

/* The library opened and its functions found, once: it stays till the launcher
 * ends, as a GPU's driver under it may not bear being unloaded. The launcher
 * exports none of its SDL3's names, so SDL2's own calls find SDL2's. */
static bool S2_Load(void)
{
    SDL_SharedObject *lib;

    if (s2.loaded) {
        return true;
    }
    lib = SDL_LoadObject(S2_LIBRARY);
    if (!lib) {
        return false;
    }
#define F(ret, name, args)                                        \
    s2.name = (ret (*) args)SDL_LoadFunction(lib, "SDL_" #name);  \
    if (!s2.name) {                                               \
        return false;                                             \
    }
    S2_FUNCS(F)
#undef F

    /* The signals are the launcher's own, the screen may sleep in its menus,
     * and the pads are read whatever SDL2 thinks has the focus: SDL3 judges
     * that. */
    s2.SetHint("SDL_NO_SIGNAL_HANDLERS", "1");
    s2.SetHint("SDL_VIDEO_ALLOW_SCREENSAVER", "1");
    s2.SetHint("SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1");
    s2.loaded = true;
    return true;
}

/* While the launcher waits for an event, SDL3 looks for one a thousand times a
 * second, and each look has SDL2 read every device it has open: 5% of a core
 * on the R36H. SDL2 is asked every 4 ms at the most, and for the pads come
 * and gone every 250. */
#define S2_EVENTS_MS 4
#define S2_DETECT_MS 250

static bool S2_Due(Uint64 *asked, Uint64 every_ms)
{
    const Uint64 now = SDL_GetTicks();

    if (*asked && now - *asked < every_ms) {
        return false;
    }
    *asked = now;
    return true;
}

// ---- the window

struct SDL_VideoData
{
    bool up;           // SDL2's video
    void *window;      // SDL2's window, or NULL
    SDL_Window *shown; // SDL3's, that it is
    Uint64 asked;      // S2_Due, for its events
};

/* SDL2's video is up while a window is, no longer: SDL3's stays through the
 * game, which is to find the display and the console's keyboard as a port
 * started on its own does. An SDL2 that finds no display may take a driver
 * that shows nothing: no window then, not one no player sees. */
static bool S2_VideoUp(SDL_VideoDevice *_this)
{
    const char *name;

    if (_this->internal->up) {
        return true;
    }
    if (!S2_Load()) {
        return false;
    }
    if (s2.InitSubSystem(S2_INIT_VIDEO) < 0) {
        return SDL_SetError("SDL2's video: %s", s2.GetError());
    }
    name = s2.GetCurrentVideoDriver();
    if (!name || SDL_strcasecmp(name, "offscreen") == 0 || SDL_strcasecmp(name, "dummy") == 0) {
        s2.QuitSubSystem(S2_INIT_VIDEO);
        return SDL_SetError("SDL2 finds no display (its driver: %s)", name ? name : "none");
    }
    // Named as SDL2 names what it draws by: "KMSDRM", "mali", "wayland"
    _this->name = name;
    _this->internal->up = true;
    return true;
}

static void S2_VideoDown(SDL_VideoDevice *_this)
{
    if (_this->internal->up) {
        s2.QuitSubSystem(S2_INIT_VIDEO);
        _this->internal->up = false;
    }
}

static bool S2_VideoInit(SDL_VideoDevice *_this)
{
    S2_DisplayMode mode2;
    SDL_DisplayMode mode;

    if (!S2_VideoUp(_this)) {
        return false;
    }
    SDL_zero(mode2);
    if (s2.GetDesktopDisplayMode(0, &mode2) < 0) {
        return SDL_SetError("SDL2's display: %s", s2.GetError());
    }
    SDL_zero(mode);
    mode.format = SDL_PIXELFORMAT_XRGB8888;
    mode.w = mode2.w;
    mode.h = mode2.h;
    mode.refresh_rate = (float)mode2.refresh_rate;
    return SDL_AddBasicVideoDisplay(&mode) != 0;
}

static void S2_VideoQuit(SDL_VideoDevice *_this)
{
    S2_VideoDown(_this);
}

static bool S2_CreateSDLWindow(SDL_VideoDevice *_this, SDL_Window *window, SDL_PropertiesID create_props)
{
    SDL_VideoData *data = _this->internal;
    const SDL_DisplayMode *mode = &_this->displays[0]->desktop_mode;
    Uint32 flags = S2_WINDOW_OPENGL | S2_WINDOW_SHOWN | S2_WINDOW_ALLOW_HIGHDPI;
    int w, h;

    /* One with no OpenGL ES is none of SDL2's yet: SDL3's renderer makes it
     * again with it (SDL_RecreateWindow), before anything is drawn. */
    if (!(window->flags & SDL_WINDOW_OPENGL)) {
        return true;
    }
    if (data->window) {
        return SDL_SetError("SDL2 has the display's one window already");
    }
    if (!S2_VideoUp(_this)) {
        return false;
    }

    s2.GL_SetAttribute(S2_GL_RED_SIZE, _this->gl_config.red_size);
    s2.GL_SetAttribute(S2_GL_GREEN_SIZE, _this->gl_config.green_size);
    s2.GL_SetAttribute(S2_GL_BLUE_SIZE, _this->gl_config.blue_size);
    s2.GL_SetAttribute(S2_GL_ALPHA_SIZE, _this->gl_config.alpha_size);
    s2.GL_SetAttribute(S2_GL_DEPTH_SIZE, _this->gl_config.depth_size);
    s2.GL_SetAttribute(S2_GL_STENCIL_SIZE, _this->gl_config.stencil_size);
    s2.GL_SetAttribute(S2_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    s2.GL_SetAttribute(S2_GL_CONTEXT_MAJOR_VERSION, _this->gl_config.major_version);
    s2.GL_SetAttribute(S2_GL_CONTEXT_MINOR_VERSION, _this->gl_config.minor_version);

    /* The display's size from the first, not switched to full screen: the
     * TrimUI handhelds' SDL2 deadlocks switching an OpenGL ES window, as
     * DXEngine's window has it (DXE_SDL2_BORDERLESS_FULLSCREEN). A compositor
     * is asked for it. */
    if (SDL_strcasecmp(_this->name, "wayland") == 0) {
        flags |= S2_WINDOW_FULLSCREEN_DESKTOP;
    } else {
        flags |= S2_WINDOW_BORDERLESS;
    }
    data->window = s2.CreateWindow("DXLauncher", S2_WINDOWPOS_UNDEFINED, S2_WINDOWPOS_UNDEFINED, mode->w, mode->h, flags);
    if (!data->window) {
        SDL_SetError("SDL2's window: %s", s2.GetError());
        S2_VideoDown(_this);
        return false;
    }
    data->shown = window;
    s2.ShowCursor(0);
    s2.GetWindowSize(data->window, &w, &h);
    SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, w, h);
    return true;
}

static void S2_DestroySDLWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    SDL_VideoData *data = _this->internal;

    if (data->window && window == data->shown) {
        s2.DestroyWindow(data->window);
        data->window = NULL;
        data->shown = NULL;
        S2_VideoDown(_this);
    }
}

static void S2_GetWindowSizeInPixels(SDL_VideoDevice *_this, SDL_Window *window, int *w, int *h)
{
    SDL_VideoData *data = _this->internal;

    if (data->window && window == data->shown) {
        s2.GL_GetDrawableSize(data->window, w, h);
    } else {
        *w = window->w;
        *h = window->h;
    }
}

/* SDL2's events. Not its focus: the launcher's window is alone and full
 * screen, and has SDL3's from SDL_ShowWindow, without which SDL3 drops the
 * pads' events. A keyboard's keys, and not the volume and power keys a
 * handheld has for one. */
static void S2_PumpEvents(SDL_VideoDevice *_this)
{
    SDL_VideoData *data = _this->internal;
    SDL_Window *window = data->shown;
    S2_Event e;

    if (!data->up || !S2_Due(&data->asked, S2_EVENTS_MS)) {
        return;
    }
    while (s2.PollEvent(&e)) {
        switch (e.type) {
        case S2_QUIT:
            SDL_SendQuit();
            break;
        case S2_WINDOWEVENT:
            if (!window) {
                break;
            }
            if (e.window.event == S2_WINDOWEVENT_SIZE_CHANGED) {
                SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_RESIZED, e.window.data1, e.window.data2);
            } else if (e.window.event == S2_WINDOWEVENT_EXPOSED) {
                SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_EXPOSED, 0, 0);
            } else if (e.window.event == S2_WINDOWEVENT_CLOSE) {
                SDL_SendWindowEvent(window, SDL_EVENT_WINDOW_CLOSE_REQUESTED, 0, 0);
            }
            break;
        case S2_KEYDOWN:
        case S2_KEYUP:
            if (e.key.scancode <= SDL_SCANCODE_APPLICATION ||
                (e.key.scancode >= SDL_SCANCODE_LCTRL && e.key.scancode <= SDL_SCANCODE_RGUI)) {
                SDL_SendKeyboardKey(0, SDL_GLOBAL_KEYBOARD_ID, 0, (SDL_Scancode)e.key.scancode, e.type == S2_KEYDOWN);
            }
            break;
        case S2_TEXTINPUT:
            SDL_SendKeyboardText(e.text.text);
            break;
        case S2_MOUSEMOTION:
            SDL_SendMouseMotion(0, window, SDL_GLOBAL_MOUSE_ID, false, (float)e.motion.x, (float)e.motion.y);
            break;
        case S2_MOUSEBUTTONDOWN:
        case S2_MOUSEBUTTONUP:
            SDL_SendMouseButton(0, window, SDL_GLOBAL_MOUSE_ID, e.button.button, e.type == S2_MOUSEBUTTONDOWN);
            break;
        case S2_MOUSEWHEEL:
            SDL_SendMouseWheel(0, window, SDL_GLOBAL_MOUSE_ID, (float)e.wheel.x, (float)e.wheel.y, SDL_MOUSEWHEEL_NORMAL);
            break;
        }
    }
}

// ---- OpenGL ES, loaded by SDL2 with the window

static bool S2_GL_LoadLibrary(SDL_VideoDevice *_this, const char *path)
{
    return true;
}

static SDL_FunctionPointer S2_GL_GetProcAddress(SDL_VideoDevice *_this, const char *proc)
{
    return (SDL_FunctionPointer)s2.GL_GetProcAddress(proc);
}

static SDL_GLContext S2_GL_CreateContext(SDL_VideoDevice *_this, SDL_Window *window)
{
    void *context = s2.GL_CreateContext(_this->internal->window);

    if (!context) {
        SDL_SetError("SDL2's OpenGL ES: %s", s2.GetError());
    }
    return (SDL_GLContext)context;
}

static bool S2_GL_MakeCurrent(SDL_VideoDevice *_this, SDL_Window *window, SDL_GLContext context)
{
    if (s2.GL_MakeCurrent(window ? _this->internal->window : NULL, context) < 0) {
        return SDL_SetError("SDL2's OpenGL ES: %s", s2.GetError());
    }
    return true;
}

static bool S2_GL_SetSwapInterval(SDL_VideoDevice *_this, int interval)
{
    if (s2.GL_SetSwapInterval(interval) < 0) {
        return SDL_SetError("SDL2's swap interval: %s", s2.GetError());
    }
    return true;
}

static bool S2_GL_GetSwapInterval(SDL_VideoDevice *_this, int *interval)
{
    *interval = s2.GL_GetSwapInterval();
    return true;
}

static bool S2_GL_SwapWindow(SDL_VideoDevice *_this, SDL_Window *window)
{
    s2.GL_SwapWindow(_this->internal->window);
    return true;
}

static bool S2_GL_DestroyContext(SDL_VideoDevice *_this, SDL_GLContext context)
{
    s2.GL_DeleteContext(context);
    return true;
}

static void S2_GL_DefaultProfileConfig(SDL_VideoDevice *_this, int *mask, int *major, int *minor)
{
    *mask = SDL_GL_CONTEXT_PROFILE_ES;
    *major = 2;
    *minor = 0;
}

static void S2_DeleteDevice(SDL_VideoDevice *device)
{
    SDL_free(device->internal);
    SDL_free(device);
}

/* Always made, SDL2 looked for by S2_VideoInit: SDL_Init then says what SDL2
 * said, where a driver that declines here is "No available video device". */
static SDL_VideoDevice *S2_CreateDevice(void)
{
    SDL_VideoDevice *device = (SDL_VideoDevice *)SDL_calloc(1, sizeof(SDL_VideoDevice));

    if (!device) {
        return NULL;
    }
    device->internal = (SDL_VideoData *)SDL_calloc(1, sizeof(SDL_VideoData));
    if (!device->internal) {
        SDL_free(device);
        return NULL;
    }
    device->free = S2_DeleteDevice;
    device->device_caps = VIDEO_DEVICE_CAPS_FULLSCREEN_ONLY;

    device->VideoInit = S2_VideoInit;
    device->VideoQuit = S2_VideoQuit;
    device->CreateSDLWindow = S2_CreateSDLWindow;
    device->DestroyWindow = S2_DestroySDLWindow;
    device->GetWindowSizeInPixels = S2_GetWindowSizeInPixels;
    device->PumpEvents = S2_PumpEvents;

    device->GL_LoadLibrary = S2_GL_LoadLibrary;
    device->GL_GetProcAddress = S2_GL_GetProcAddress;
    device->GL_CreateContext = S2_GL_CreateContext;
    device->GL_MakeCurrent = S2_GL_MakeCurrent;
    device->GL_SetSwapInterval = S2_GL_SetSwapInterval;
    device->GL_GetSwapInterval = S2_GL_GetSwapInterval;
    device->GL_SwapWindow = S2_GL_SwapWindow;
    device->GL_DestroyContext = S2_GL_DestroyContext;
    device->GL_DefaultProfileConfig = S2_GL_DefaultProfileConfig;

    return device;
}

VideoBootStrap PRIVATE_bootstrap = {
    "sdl2",
    "The device's own SDL2",
    S2_CreateDevice,
    NULL, // no ShowMessageBox
    false
};

// ---- the pads

struct joystick_hwdata
{
    void *pad;    // SDL2's SDL_Joystick
    Uint64 asked; // S2_Due, for its state
};

typedef struct S2_Pad
{
    SDL_JoystickID id; // SDL3's
    Sint32 instance;   // SDL2's
    SDL_GUID guid;
    char *name;
} S2_Pad;

static S2_Pad *s2_pads;
static int s2_num_pads;
static Uint64 s2_detected; // S2_Due, for the pads come and gone

// Where SDL2 has a pad now, or -1 once it is gone
static int S2_PadIndex(Sint32 instance)
{
    int i, n = s2.NumJoysticks();

    for (i = 0; i < n; i++) {
        if (s2.JoystickGetDeviceInstanceID(i) == instance) {
            return i;
        }
    }
    return -1;
}

static void S2_AddPad(int index, Sint32 instance)
{
    S2_Pad *pads = (S2_Pad *)SDL_realloc(s2_pads, (s2_num_pads + 1) * sizeof(*pads));
    const char *name = s2.JoystickNameForIndex(index);
    S2_Pad *pad;
    char *mapping;

    if (!pads) {
        return;
    }
    s2_pads = pads;
    pad = &pads[s2_num_pads++];
    pad->id = SDL_GetNextObjectID();
    pad->instance = instance;
    pad->guid = s2.JoystickGetDeviceGUID(index);
    pad->name = SDL_strdup(name ? name : "Controller");

    /* A pad SDL3 has no mapping of, by SDL2's own, the game's: from a table
     * its firmware built in, or made from what the pad says of itself. */
    mapping = SDL_GetGamepadMappingForGUID(pad->guid);
    if (!mapping) {
        char *mapping2 = s2.GameControllerMappingForDeviceIndex(index);
        if (mapping2) {
            SDL_AddGamepadMapping(mapping2);
            s2.free(mapping2);
        }
    }
    SDL_free(mapping);
    SDL_PrivateJoystickAdded(pad->id);
}

static void S2_RemovePad(int i)
{
    const SDL_JoystickID id = s2_pads[i].id;

    SDL_free(s2_pads[i].name);
    s2_num_pads--;
    SDL_memmove(&s2_pads[i], &s2_pads[i + 1], (s2_num_pads - i) * sizeof(*s2_pads));
    SDL_PrivateJoystickRemoved(id);
}

static void S2_JoystickDetect(void)
{
    int i, k, n;

    if (!S2_Due(&s2_detected, S2_DETECT_MS)) {
        return;
    }
    s2.JoystickUpdate();
    for (i = s2_num_pads - 1; i >= 0; i--) {
        if (S2_PadIndex(s2_pads[i].instance) < 0) {
            S2_RemovePad(i);
        }
    }
    n = s2.NumJoysticks();
    for (i = 0; i < n; i++) {
        const Sint32 instance = s2.JoystickGetDeviceInstanceID(i);
        for (k = 0; k < s2_num_pads && s2_pads[k].instance != instance; k++) {
        }
        if (k == s2_num_pads && instance >= 0) {
            S2_AddPad(i, instance);
        }
    }
}

static bool S2_JoystickInit(void)
{
    if (!S2_Load()) {
        return false;
    }
    if (s2.InitSubSystem(S2_INIT_JOYSTICK) < 0) {
        return SDL_SetError("SDL2's pads: %s", s2.GetError());
    }
    s2.JoystickEventState(0); // their state is read, S2_JoystickUpdate
    s2_detected = 0;
    S2_JoystickDetect();
    return true;
}

static void S2_JoystickQuit(void)
{
    int i;

    for (i = 0; i < s2_num_pads; i++) {
        SDL_free(s2_pads[i].name);
    }
    SDL_free(s2_pads);
    s2_pads = NULL;
    s2_num_pads = 0;
    if (s2.loaded) {
        s2.QuitSubSystem(S2_INIT_JOYSTICK);
    }
}

static int S2_JoystickGetCount(void)
{
    return s2_num_pads;
}

static bool S2_JoystickIsDevicePresent(Uint16 vendor_id, Uint16 product_id, Uint16 version, const char *name)
{
    return false; // there is no other driver to ask
}

static const char *S2_JoystickGetDeviceName(int device_index)
{
    return s2_pads[device_index].name;
}

static const char *S2_JoystickGetDevicePath(int device_index)
{
    return NULL;
}

static int S2_JoystickGetDeviceSteamVirtualGamepadSlot(int device_index)
{
    return -1;
}

static int S2_JoystickGetDevicePlayerIndex(int device_index)
{
    return -1;
}

static void S2_JoystickSetDevicePlayerIndex(int device_index, int player_index)
{
}

static SDL_GUID S2_JoystickGetDeviceGUID(int device_index)
{
    return s2_pads[device_index].guid;
}

static SDL_JoystickID S2_JoystickGetDeviceInstanceID(int device_index)
{
    return s2_pads[device_index].id;
}

static bool S2_JoystickOpen(SDL_Joystick *joystick, int device_index)
{
    const int index = S2_PadIndex(s2_pads[device_index].instance);
    void *pad;

    joystick->hwdata = (struct joystick_hwdata *)SDL_calloc(1, sizeof(*joystick->hwdata));
    if (!joystick->hwdata) {
        return false;
    }
    pad = index < 0 ? NULL : s2.JoystickOpen(index);
    if (!pad) {
        SDL_free(joystick->hwdata);
        joystick->hwdata = NULL;
        return SDL_SetError("SDL2's pad: %s", index < 0 ? "gone" : s2.GetError());
    }
    joystick->hwdata->pad = pad;
    joystick->naxes = s2.JoystickNumAxes(pad);
    joystick->nbuttons = s2.JoystickNumButtons(pad);
    joystick->nhats = s2.JoystickNumHats(pad);
    return true;
}

static void S2_JoystickClose(SDL_Joystick *joystick)
{
    if (joystick->hwdata) {
        s2.JoystickClose(joystick->hwdata->pad);
        SDL_free(joystick->hwdata);
        joystick->hwdata = NULL;
    }
}

static void S2_JoystickUpdate(SDL_Joystick *joystick)
{
    void *pad = joystick->hwdata->pad;
    const Uint64 now = SDL_GetTicksNS();
    int i;

    if (!S2_Due(&joystick->hwdata->asked, S2_EVENTS_MS)) {
        return;
    }
    s2.JoystickUpdate();
    for (i = 0; i < joystick->naxes; i++) {
        SDL_SendJoystickAxis(now, joystick, (Uint8)i, s2.JoystickGetAxis(pad, i));
    }
    for (i = 0; i < joystick->nbuttons; i++) {
        SDL_SendJoystickButton(now, joystick, (Uint8)i, s2.JoystickGetButton(pad, i) != 0);
    }
    for (i = 0; i < joystick->nhats; i++) {
        SDL_SendJoystickHat(now, joystick, (Uint8)i, s2.JoystickGetHat(pad, i));
    }
}

// SDL3 times it, and asks again while it lasts
static bool S2_JoystickRumble(SDL_Joystick *joystick, Uint16 low_frequency_rumble, Uint16 high_frequency_rumble)
{
    if (s2.JoystickRumble(joystick->hwdata->pad, low_frequency_rumble, high_frequency_rumble, SDL_MAX_RUMBLE_DURATION_MS) < 0) {
        return SDL_Unsupported();
    }
    return true;
}

static bool S2_JoystickRumbleTriggers(SDL_Joystick *joystick, Uint16 left_rumble, Uint16 right_rumble)
{
    return SDL_Unsupported();
}

static bool S2_JoystickSetLED(SDL_Joystick *joystick, Uint8 red, Uint8 green, Uint8 blue)
{
    return SDL_Unsupported();
}

static bool S2_JoystickSendEffect(SDL_Joystick *joystick, const void *data, int size)
{
    return SDL_Unsupported();
}

static bool S2_JoystickSetSensorsEnabled(SDL_Joystick *joystick, bool enabled)
{
    return SDL_Unsupported();
}

static bool S2_JoystickGetGamepadMapping(int device_index, SDL_GamepadMapping *out)
{
    return false; // S2_AddPad
}

SDL_JoystickDriver SDL_PRIVATE_JoystickDriver = {
    S2_JoystickInit,
    S2_JoystickGetCount,
    S2_JoystickDetect,
    S2_JoystickIsDevicePresent,
    S2_JoystickGetDeviceName,
    S2_JoystickGetDevicePath,
    S2_JoystickGetDeviceSteamVirtualGamepadSlot,
    S2_JoystickGetDevicePlayerIndex,
    S2_JoystickSetDevicePlayerIndex,
    S2_JoystickGetDeviceGUID,
    S2_JoystickGetDeviceInstanceID,
    S2_JoystickOpen,
    S2_JoystickRumble,
    S2_JoystickRumbleTriggers,
    S2_JoystickSetLED,
    S2_JoystickSendEffect,
    S2_JoystickSetSensorsEnabled,
    S2_JoystickUpdate,
    S2_JoystickClose,
    S2_JoystickQuit,
    S2_JoystickGetGamepadMapping
};

#endif // SDL_VIDEO_DRIVER_PRIVATE && SDL_JOYSTICK_PRIVATE
