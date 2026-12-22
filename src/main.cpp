#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "render.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

using namespace fold;

static SDL_Keycode button(int code) {
    switch (code) {
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return SDLK_UP;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return SDLK_DOWN;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return SDLK_LEFT;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return SDLK_RIGHT;
        case SDL_CONTROLLER_BUTTON_A: return SDLK_RETURN;
        case SDL_CONTROLLER_BUTTON_B: return SDLK_z;
        case SDL_CONTROLLER_BUTTON_X: return SDLK_r;
        case SDL_CONTROLLER_BUTTON_Y: return SDLK_TAB;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return SDLK_q;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return SDLK_e;
        case SDL_CONTROLLER_BUTTON_BACK: return SDLK_ESCAPE;
        case SDL_CONTROLLER_BUTTON_START: return SDLK_F12;
        default: return SDLK_UNKNOWN;
    }
}

static int play(int argc, char** argv) {
    bool es = false, handheld = false, recording = false;
    int chapter = 0;
    std::string replay;
    for (int index = 1; index < argc; ++index) {
        std::string option = argv[index];
        if (option == "--es") es = true;
        else if (option == "--brick") es = handheld = true;
        else if (option == "--capture") recording = true;
        else if (option == "--stage" && index+1 < argc) chapter = std::stoi(argv[++index])-1;
        else if (option == "--moves" && index+1 < argc) replay = argv[++index];
        else throw std::runtime_error("Use --brick --es --stage N --moves UDLRF --capture");
    }

    auto levels = load("levels");
    int count = int(levels.size());
    if (chapter < 0 || chapter >= count) throw std::runtime_error("Invalid stage");
    Game game(levels[chapter]);
    for (char action : replay) {
        bool moved = action == 'F' ? game.foldRoom() : game.move(action);
        if (!moved) throw std::runtime_error("Invalid replay");
    }
    State previous = game.state;
    Geometry models;
    View view;

    SDL_SetMainReady();
#if defined(__linux__)
    if (!handheld && SDL_getenv("WSL_DISTRO_NAME") && SDL_getenv("WAYLAND_DISPLAY")) {
        const char* display = SDL_getenv("DISPLAY");
        if (display && *display) SDL_setenv("SDL_VIDEODRIVER","x11",0);
        SDL_setenv("LIBGL_ALWAYS_SOFTWARE","1",0);
    }
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) throw std::runtime_error(SDL_GetError());
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,es ? 0 : 1);
    if (es) SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    Uint32 flags = SDL_WINDOW_OPENGL | (handheld ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE);
    if (recording && !handheld) flags |= SDL_WINDOW_HIDDEN;
    auto window = SDL_CreateWindow("Foldlight / Brick",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                   960,720,flags);
    if (!window) throw std::runtime_error(SDL_GetError());
    auto context = SDL_GL_CreateContext(window);
    if (!context) throw std::runtime_error(SDL_GetError());
    SDL_GL_SetSwapInterval(1);
    if (handheld) SDL_ShowCursor(SDL_DISABLE);
    initRenderer(es);
    SDL_GameControllerAddMappingsFromFile("gamecontrollerdb.txt");
    SDL_GameController* pad = nullptr;
    for (int index = 0; index < SDL_NumJoysticks(); ++index) {
        char guid[64]{};
        SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(index),guid,sizeof guid);
        std::cout << "Device " << index << " " << guid << " " << SDL_JoystickNameForIndex(index) << std::endl;
        if (!pad && SDL_IsGameController(index)) pad = SDL_GameControllerOpen(index);
    }
    auto raw = !pad && SDL_NumJoysticks() ? SDL_JoystickOpen(0) : nullptr;
    int mapping[32];
    for (int index = 0; index < 32; ++index) mapping[index] = index;
    std::ifstream buttons("buttons.txt");
    int rawId, logical;
    while (buttons >> rawId >> logical)
        if (rawId >= 0 && rawId < 32) mapping[rawId] = logical;

    bool running = true, snap = recording;
    float changed = -1, expires = 0;
    std::string notice;
    int lastAxis[2]{};
    auto select = [&](int target) {
        chapter = (target+count)%count;
        game = Game(levels[chapter]);
        previous = game.state;
        changed = -1;
        view = {};
        expires = 0;
        notice.clear();
    };
    auto restart = [&]() {
        game.reset();
        previous = game.state;
        changed = -1;
        expires = 0;
        notice.clear();
    };
    Uint32 previousTicks = SDL_GetTicks();
    while (running) {
        Uint32 start = SDL_GetTicks();
        float delta = std::min(.1f,(start-previousTicks)/1000.f);
        previousTicks = start;
        float now = start/1000.f;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            SDL_Keycode key = SDLK_UNKNOWN;
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_KEYDOWN && !event.key.repeat) key = event.key.keysym.sym;
            if (pad && event.type == SDL_CONTROLLERBUTTONDOWN) key = button(event.cbutton.button);
            if (raw && event.type == SDL_JOYBUTTONDOWN && event.jbutton.button < 32) {
                std::cout << "Raw button " << int(event.jbutton.button) << std::endl;
                key = button(mapping[event.jbutton.button]);
            }
            if (raw && event.type == SDL_JOYHATMOTION) {
                switch (event.jhat.value) {
                    case SDL_HAT_LEFT: key = SDLK_LEFT; break;
                    case SDL_HAT_RIGHT: key = SDLK_RIGHT; break;
                    case SDL_HAT_UP: key = SDLK_UP; break;
                    case SDL_HAT_DOWN: key = SDLK_DOWN; break;
                }
            }
            if ((raw && event.type == SDL_JOYAXISMOTION) || (pad && event.type == SDL_CONTROLLERAXISMOTION)) {
                int axis = raw ? event.jaxis.axis : event.caxis.axis;
                int value = raw ? event.jaxis.value : event.caxis.value;
                int sign = (value > 18000) - (value < -18000);
                if (axis < 2) {
                    if (sign && sign != lastAxis[axis])
                        key = axis == 0 ? (sign > 0 ? SDLK_RIGHT : SDLK_LEFT) : (sign > 0 ? SDLK_DOWN : SDLK_UP);
                    lastAxis[axis] = sign;
                }
            }
            if (key == SDLK_UNKNOWN) continue;
            if (key == SDLK_ESCAPE) running = false;
            else if (key == SDLK_F12) snap = true;
            else if (game.gameOver()) {
                if (key == SDLK_r) restart();
            } else if (key == SDLK_TAB) {
                bool lab = !view.lab;
                view = {};
                view.lab = lab;
            } else if (key == SDLK_RETURN && game.won()) select(chapter+1);
            else if (key >= SDLK_1 && key <= SDLK_9 && key-SDLK_1 < count) select(key-SDLK_1);
            else if (key == SDLK_o || key == SDLK_i) {
                try {
                    if (key == SDLK_o) writeObj(models.gem,"beacon-export.obj");
                    else models.gem = readObj("beacon-export.obj");
                    notice = key == SDLK_o ? "SAVED OBJ" : "LOADED OBJ";
                } catch (const std::exception& error) {
                    std::cerr << error.what() << '\n';
                    notice = "OBJ ERROR";
                }
                expires = now+1.2f;
            } else if (view.lab) {
                if (key == SDLK_LEFT) view.yaw -= .16f;
                if (key == SDLK_RIGHT) view.yaw += .16f;
                if (key == SDLK_UP) view.pitch += .1f;
                if (key == SDLK_DOWN) view.pitch -= .1f;
                if (key == SDLK_w) view.panY += .09f;
                if (key == SDLK_s) view.panY -= .09f;
                if (key == SDLK_a) view.panX -= .09f;
                if (key == SDLK_d) view.panX += .09f;
                if (key == SDLK_q) view.zoom /= 1.12f;
                if (key == SDLK_e) view.zoom *= 1.12f;
                if (key == SDLK_j) view.lightX -= 1;
                if (key == SDLK_l) view.lightX += 1;
                if (key == SDLK_MINUS) view.strength -= .25f;
                if (key == SDLK_EQUALS) view.strength += .25f;
                if (key == SDLK_RETURN && !game.won()) view.strength = view.strength >= 2.f ? 0.f : view.strength+.5f;
                if (key == SDLK_t || key == SDLK_r) view.texture = (view.texture+1)%3;
                if (key == SDLK_m || key == SDLK_z) view.paint ^= 1;
                if (key == SDLK_f) { view = {}; view.lab = true; }
                view.zoom = std::clamp(view.zoom,.4f,3.f);
                view.pitch = std::clamp(view.pitch,.28f,1.56f);
                view.strength = std::clamp(view.strength,0.f,4.f);
            } else if (key == SDLK_q || key == SDLK_e) select(chapter+(key == SDLK_q ? -1 : 1));
            else {
                State before = game.state;
                bool moved = false;
                if (key == SDLK_z || key == SDLK_BACKSPACE) moved = game.undo();
                if (key == SDLK_r) restart();
                if (key == SDLK_f || (key == SDLK_RETURN && game.level.fold.enabled && !game.won()))
                    moved = game.foldRoom();
                if (key == SDLK_UP || key == SDLK_w) moved = game.move('U');
                if (key == SDLK_DOWN || key == SDLK_s) moved = game.move('D');
                if (key == SDLK_LEFT || key == SDLK_a) moved = game.move('L');
                if (key == SDLK_RIGHT || key == SDLK_d) moved = game.move('R');
                if (moved) { previous = before; changed = now; }
            }
        }
        int width, height;
        SDL_GL_GetDrawableSize(window,&width,&height);
        if (width < 1 || height < 1) { SDL_Delay(20); continue; }
        float portion = std::clamp((now-changed)/.16f,0.f,1.f);
        float progress = portion*portion*(3-2*portion);
        game.tick(delta);
        if (game.touchGuard(previous,progress)) {
            notice = "HIT / HP "+std::to_string(game.health)+"/"+std::to_string(Game::maxHealth);
            expires = now+1.f;
        }
        draw(models,{game,previous,view,chapter,count,width,height,now,progress,handheld,now < expires ? notice : ""});
        if (snap) {
            std::string path = recording ? "preview-"+std::to_string(chapter+1)+".bmp" :
                                           "fold-"+std::to_string(start)+".bmp";
            capture(path,width,height);
            std::cout << "Saved " << path << " steps=" << game.history.size() << " won=" << game.won() << std::endl;
            snap = false;
        }
        SDL_GL_SwapWindow(window);
        if (recording) running = false;
        Uint32 elapsed = SDL_GetTicks()-start;
        Uint32 interval = handheld ? 33 : 16;
        if (elapsed < interval) SDL_Delay(interval-elapsed);
    }
    if (pad) SDL_GameControllerClose(pad);
    if (raw) SDL_JoystickClose(raw);
    closeRenderer();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

int main(int argc, char** argv) try {
    return play(argc,argv);
} catch (const std::exception& error) {
    std::cerr << "Foldlight: " << error.what() << std::endl;
    SDL_Quit();
    return 1;
}
