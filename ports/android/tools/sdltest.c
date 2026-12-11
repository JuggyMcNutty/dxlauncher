/* The chain proven before the engine enters it: SDL3's window full screen,
 * a colour that each pad button changes, every pad event logged (logcat,
 * tag SDL/APP), and its end after <seconds> (the first word, 20 if none)
 * or at Back. Built by port.sh as libmain.so (scripts/dx.sh deploy android
 * --sdltest). */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    int seconds = argc > 1 ? atoi(argv[1]) : 20;
    SDL_Log("sdltest: %d words, %d s", argc, seconds);
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD)) {
        SDL_Log("sdltest: SDL_Init: %s", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("sdltest", 0, 0, SDL_WINDOW_FULLSCREEN);
    SDL_Renderer *ren = win ? SDL_CreateRenderer(win, NULL) : NULL;
    if (!ren) {
        SDL_Log("sdltest: window: %s", SDL_GetError());
        return 1;
    }
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(win, &w, &h);
    SDL_Log("sdltest: window %dx%d, renderer %s, video %s", w, h, SDL_GetRendererName(ren),
        SDL_GetCurrentVideoDriver());
    Uint8 r = 40, g = 40, b = 120;
    Uint64 end = SDL_GetTicks() + (Uint64)seconds * 1000;
    int run = 1;
    while (run && SDL_GetTicks() < end) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
            case SDL_EVENT_QUIT:
                run = 0;
                break;
            case SDL_EVENT_GAMEPAD_ADDED: {
                SDL_Gamepad *pad = SDL_OpenGamepad(e.gdevice.which);
                SDL_Log("sdltest: pad added: %s, type %s, vendor %04x product %04x, mapping %s",
                    SDL_GetGamepadName(pad), SDL_GetGamepadStringForType(SDL_GetGamepadType(pad)),
                    SDL_GetGamepadVendor(pad), SDL_GetGamepadProduct(pad),
                    pad ? SDL_GetGamepadMapping(pad) : "none");
                break;
            }
            case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
                SDL_Log("sdltest: button %s down",
                    SDL_GetGamepadStringForButton((SDL_GamepadButton)e.gbutton.button));
                r = (Uint8)(r + 70); g = (Uint8)(g + 30 * e.gbutton.button);
                if (e.gbutton.button == SDL_GAMEPAD_BUTTON_BACK)
                    run = 0;
                break;
            case SDL_EVENT_GAMEPAD_AXIS_MOTION:
                if (e.gaxis.value > 16000 || e.gaxis.value < -16000)
                    SDL_Log("sdltest: axis %s %d",
                        SDL_GetGamepadStringForAxis((SDL_GamepadAxis)e.gaxis.axis), e.gaxis.value);
                break;
            case SDL_EVENT_KEY_DOWN:
                SDL_Log("sdltest: key %s", SDL_GetKeyName(e.key.key));
                break;
            case SDL_EVENT_DID_ENTER_BACKGROUND:
                SDL_Log("sdltest: background");
                break;
            case SDL_EVENT_DID_ENTER_FOREGROUND:
                SDL_Log("sdltest: foreground");
                break;
            }
        }
        SDL_SetRenderDrawColor(ren, r, g, b, 255);
        SDL_RenderClear(ren);
        SDL_RenderPresent(ren);
    }
    SDL_Log("sdltest: done");
    SDL_Quit();
    return 0;
}
