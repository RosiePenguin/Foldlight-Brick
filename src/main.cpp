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
    bool es = false, handheld = false, recording = false, direct = false;
    int chapter = 0, benchmark = 0;
    View defaults;
    std::string replay;
    for (int index = 1; index < argc; ++index) {
        std::string option = argv[index];
        if (option == "--es") es = true;
        else if (option == "--brick") es = handheld = true;
        else if (option == "--capture") recording = true;
        else if (option == "--no-shadows") defaults.shadows = false;
        else if (option == "--no-bloom") defaults.bloom = false;
        else if (option == "--normals") defaults.normalViz = true;
        else if (option == "--wire") defaults.wire = true;
        else if (option == "--studio") defaults.lab = defaults.studio = true;
        else if (option == "--material" && index+1 < argc) {
            defaults.material = std::stoi(argv[++index]);
            if (defaults.material < 0 || defaults.material > 2) throw std::runtime_error("Invalid material");
        }
        else if (option == "--benchmark" && index+1 < argc) {
            benchmark = std::stoi(argv[++index]);
            if (benchmark < 1 || benchmark > 100000) throw std::runtime_error("Invalid frame count");
        }
        else if (option == "--stage" && index+1 < argc) {
            chapter = std::stoi(argv[++index])-1;
            direct = true;
        }
        else if (option == "--moves" && index+1 < argc) replay = argv[++index];
        else throw std::runtime_error("Unknown or incomplete option " + option);
    }

    auto levels = load("levels");
    int count = int(levels.size());
    if (chapter < 0 || chapter >= count) throw std::runtime_error("Invalid stage");
    Game game(levels[chapter]);
    for (char action : replay) {
        if (!(action == 'F' ? game.foldRoom() : game.move(action)))
            throw std::runtime_error("Invalid replay");
    }
    State previous = game.state;
    Geometry models;
    if (handheld) defaults.bloom = false;
    if (defaults.studio) defaults.pitch = .52f;
    View view = defaults;

    SDL_SetMainReady();
#if defined(__linux__)
    if (!handheld && SDL_getenv("WSL_DISTRO_NAME") && SDL_getenv("WAYLAND_DISPLAY")) {
        const char* display = SDL_getenv("DISPLAY");
        if (display && *display) SDL_setenv("SDL_VIDEODRIVER","x11",0);
        SDL_setenv("LIBGL_ALWAYS_SOFTWARE","1",0);
    }
#endif
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) throw std::runtime_error(SDL_GetError());
    std::optional<Audio> audio;
    if (!recording && !benchmark) audio.emplace();
    auto sound = [&](Cue cue) { if (audio) audio->play(cue); };
    Progress save(count);
    const bool persist = !recording && !benchmark && replay.empty();
    const bool titleScreen = persist && !direct && !defaults.lab && !defaults.normalViz && !defaults.wire;
    bool pendingContinue = titleScreen;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,es ? 0 : 1);
    if (es) SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE,16);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
    Uint32 flags = SDL_WINDOW_OPENGL | (handheld ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_RESIZABLE);
    if ((recording || benchmark) && !handheld) flags |= SDL_WINDOW_HIDDEN;
    auto window = SDL_CreateWindow("Foldlight / Brick",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
                                   960,720,flags);
    if (!window) throw std::runtime_error(SDL_GetError());
    auto context = SDL_GL_CreateContext(window);
    if (!context) throw std::runtime_error(SDL_GetError());
    SDL_GL_SetSwapInterval(benchmark ? 0 : 1);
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
    Overlay overlay;
    overlay.levels = &levels;
    overlay.cleared = &save.cleared;
    overlay.resume = save.stage;
    for (int index = 0; index < count; ++index)
        if (!levels[index].solution.empty()) overlay.solutionStages.push_back(index);
    std::string actions = replay;
    std::vector<ReplayFrame> attempt{{game,0.f}};
    float patrolSampleTime = 0.f;
    std::vector<ReplayFrame> film;
    Game replayGame(levels[chapter]);
    View replayView = defaults;
    int stageCursor = save.stage;
    int solutionCursor = 0;
    int replayChapter = chapter;
    int replayRate = 2;
    bool docking = false;
    bool focused = true;
    constexpr float rates[] = {.25f,.5f,1.f,1.5f,2.f};

    auto flash = [&](const std::string& message, float now) {
        notice = message;
        expires = now+1.4f;
    };
    auto saveGame = [&] {
        if (!persist) return;
        save.stage = chapter;
        // A level with guards or random coins needs a fresh timed attempt.
        save.moves = game.level.guards.empty() && !game.level.coinsEnabled ? actions : std::string{};
        overlay.resume = chapter;
        if (!save.save()) std::cerr << "Foldlight: could not write progress\n";
    };
    auto select = [&](int target, bool resume) {
        std::string saved = resume && target == save.stage ? save.moves : "";
        pendingContinue = false;
        chapter = (target+count)%count;
        game = Game(levels[chapter]);
        actions.clear();
        defaults.facets = view.facets;
        view = defaults;
        attempt = {{game,0.f}};
        patrolSampleTime = 0.f;
        if (game.level.guards.empty() && !game.level.coinsEnabled) for (char action : saved) {
            if (!(action == 'F' ? game.foldRoom() : game.move(action))) {
                game.reset();
                actions.clear();
                attempt = {{game,0.f}};
                break;
            }
            actions += action;
            attempt.emplace_back(game,animationDuration(attempt.back().state,game.state));
        }
        previous = game.state;
        changed = -1;
        expires = 0;
        notice.clear();
        docking = false;
        overlay.blocked.reset();
        overlay.screen = Screen::play;
        saveGame();
    };
    if (titleScreen) {
        chapter = save.stage;
        game = Game(levels[chapter]);
        previous = game.state;
        attempt = {{game,0.f}};
        overlay.screen = Screen::menu;
    }
    auto openReplay = [&](float now, int target, bool reference) {
        if (reference) {
            Level referenceLevel = levels[target];
            referenceLevel.guards.clear();
            referenceLevel.coinsEnabled = false;
            Game demo(referenceLevel);
            std::vector<ReplayFrame> frames{{demo,0.f}};
            for (char action : referenceLevel.solution) {
                if (!(action == 'F' ? demo.foldRoom() : demo.move(action))) {
                    flash("SOLUTION UNAVAILABLE",now);
                    return;
                }
                frames.emplace_back(demo,animationDuration(frames.back().state,demo.state)+.35f);
            }
            if (!demo.won()) {
                flash("SOLUTION UNAVAILABLE",now);
                return;
            }
            replayGame = std::move(demo);
            film = std::move(frames);
            auto selected = std::find(overlay.solutionStages.begin(),overlay.solutionStages.end(),target);
            solutionCursor = int(selected-overlay.solutionStages.begin());
        } else {
            if (attempt.size() < 2) {
                flash("MAKE A MOVE TO RECORD A REPLAY",now);
                return;
            }
            replayGame = Game(game.level);
            film = attempt;
        }
        replayChapter = target;
        overlay.referenceReplay = reference;
        overlay.screen = Screen::replay;
        overlay.replayPosition = 0;
        overlay.replayEnd = int(film.size())-1;
        overlay.replayPaused = true;
        overlay.inspect = false;
        replayView = reference ? defaults : view;
        replayView.lab = replayView.studio = false;
    };
    std::vector<double> samples;
    int warmup = 30;
    Uint32 previousTick = SDL_GetTicks();
    float frameMs = 0;
    while (running) {
        Uint32 start = SDL_GetTicks();
        const float dt = (start-previousTick)/1000.f;
        float playSeconds = focused && overlay.screen == Screen::play && !view.lab
            ? std::min(.1f,dt) : 0.f;
        frameMs = frameMs*.9f + dt*100.f;
        previousTick = start;
        float now = start/1000.f;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            SDL_Keycode key = SDLK_UNKNOWN;
            if (event.type == SDL_QUIT) running = false;
            if (event.type == SDL_WINDOWEVENT) {
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_LOST) focused = false;
                if (event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) focused = true;
            }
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
            if (key == SDLK_F12) {
                snap = true;
                continue;
            }
            if (overlay.screen == Screen::menu) {
                if (key == SDLK_UP || key == SDLK_w) overlay.cursor = (overlay.cursor+4)%5;
                if (key == SDLK_DOWN || key == SDLK_s) overlay.cursor = (overlay.cursor+1)%5;
                if (key == SDLK_ESCAPE || key == SDLK_z) {
                    if (pendingContinue)
                        select(save.stage,true);
                    else overlay.screen = Screen::play;
                }
                if (key == SDLK_RETURN) {
                    if (overlay.cursor == 0) {
                        if (pendingContinue)
                            select(save.stage,true);
                        else overlay.screen = Screen::play;
                    } else if (overlay.cursor == 1) {
                        stageCursor = chapter;
                        overlay.screen = Screen::stages;
                    } else if (overlay.cursor == 2) overlay.screen = Screen::controls;
                    else if (overlay.cursor == 3) {
                        if (overlay.solutionStages.empty()) flash("NO SOLUTIONS AVAILABLE",now);
                        else overlay.screen = Screen::solutions;
                    }
                    else running = false;
                }
                continue;
            }
            if (overlay.screen == Screen::stages) {
                if (key == SDLK_ESCAPE || key == SDLK_z) { overlay.screen = Screen::menu; overlay.cursor = 1; }
                if (key == SDLK_LEFT || key == SDLK_a) stageCursor = (stageCursor+count-1)%count;
                if (key == SDLK_RIGHT || key == SDLK_d) stageCursor = (stageCursor+1)%count;
                if (key == SDLK_UP || key == SDLK_w) stageCursor = std::max(0,stageCursor-5);
                if (key == SDLK_DOWN || key == SDLK_s) stageCursor = std::min(count-1,stageCursor+5);
                if (key == SDLK_RETURN) select(stageCursor,false);
                continue;
            }
            if (overlay.screen == Screen::controls) {
                if (key == SDLK_ESCAPE || key == SDLK_z || key == SDLK_RETURN) overlay.screen = Screen::menu;
                continue;
            }
            if (overlay.screen == Screen::solutions) {
                int entries = int(overlay.solutionStages.size());
                if (key == SDLK_UP || key == SDLK_w) solutionCursor = (solutionCursor+entries-1)%entries;
                if (key == SDLK_DOWN || key == SDLK_s) solutionCursor = (solutionCursor+1)%entries;
                if (key == SDLK_ESCAPE || key == SDLK_z) {
                    overlay.screen = Screen::menu;
                    overlay.cursor = 3;
                    notice.clear();
                } else if (key == SDLK_RETURN) {
                    openReplay(now,overlay.solutionStages[solutionCursor],true);
                }
                continue;
            }
            if (overlay.screen == Screen::replay) {
                if (key == SDLK_ESCAPE || key == SDLK_z || key == SDLK_F9) {
                    overlay.screen = overlay.referenceReplay ? Screen::solutions : Screen::menu;
                    if (!overlay.referenceReplay) overlay.cursor = 0;
                    overlay.inspect = false;
                    continue;
                }
                if (key == SDLK_RETURN || key == SDLK_SPACE) {
                    if (overlay.replayPosition >= overlay.replayEnd) overlay.replayPosition = 0;
                    overlay.replayPaused = !overlay.replayPaused;
                }
                if (key == SDLK_q) replayRate = std::max(0,replayRate-1);
                if (key == SDLK_e) replayRate = std::min(4,replayRate+1);
                if (key == SDLK_TAB) { overlay.inspect = !overlay.inspect; overlay.replayPaused = true; }
                float& position = overlay.replayPosition;
                if (overlay.inspect) {
                    if (key == SDLK_LEFT) replayView.yaw -= .15f;
                    if (key == SDLK_RIGHT) replayView.yaw += .15f;
                    if (key == SDLK_UP) replayView.pitch = std::min(1.52f,replayView.pitch+.08f);
                    if (key == SDLK_DOWN) replayView.pitch = std::max(.32f,replayView.pitch-.08f);
                    if (key == SDLK_f) { replayView.yaw = defaults.yaw; replayView.pitch = defaults.pitch; }
                } else {
                    if (key == SDLK_LEFT || key == SDLK_RIGHT || key == SDLK_UP || key == SDLK_DOWN)
                        overlay.replayPaused = true;
                    if (key == SDLK_LEFT) position = std::ceil(position)-1.f;
                    if (key == SDLK_RIGHT) position = std::floor(position)+1.f;
                    if (key == SDLK_UP || key == SDLK_DOWN) {
                        position += key == SDLK_UP ? .1f : -.1f;
                        position = std::round(position*10.f)/10.f;
                    }
                    position = std::clamp(position,0.f,float(overlay.replayEnd));
                }
                continue;
            }
            if (key == SDLK_ESCAPE) {
                overlay.cursor = 0;
                overlay.screen = Screen::menu;
                saveGame();
            } else if (key == SDLK_F9) {
                openReplay(now,chapter,attempt.size() < 2 && !game.level.solution.empty());
            }
            else if (key == SDLK_TAB) {
                view.lab = !view.lab;
                view.studio = view.normalViz = view.wire = false;
                view.yaw = defaults.yaw;
                view.pitch = View{}.pitch;
                view.panX = view.panY = 0;
                view.zoom = 1;
            } else if (key == SDLK_RETURN && game.won() && !game.gameOver() && !view.lab) select(chapter+1,false);
            else if (key >= SDLK_1 && key <= SDLK_9 && key-SDLK_1 < count) select(int(key-SDLK_1),false);
            else if (key == SDLK_o || key == SDLK_i) {
                try {
                    if (key == SDLK_o) writeObj(models.gem,"beacon-export.obj");
                    else {
                        models.gem = readObj("beacon-export.obj");
                        view.facets = 0;
                    }
                    flash(key == SDLK_o ? "SAVED OBJ" : "LOADED OBJ",now);
                } catch (const std::exception& error) {
                    std::cerr << error.what() << '\n';
                    flash("OBJ ERROR",now);
                }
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
                if (key == SDLK_RETURN) view.strength = view.strength >= 2.f ? 0.f : view.strength+.5f;
                if (key == SDLK_t || key == SDLK_r) view.texture = (view.texture+1)%3;
                if (key == SDLK_m || key == SDLK_z) view.material = (view.material+1)%3;
                if (key == SDLK_c) view.paint ^= 1;
                if (key == SDLK_k) view.lightColor = (view.lightColor+1)%3;
                if (key == SDLK_n) view.normalViz = !view.normalViz;
                if (key == SDLK_v) view.wire = !view.wire;
                if (key == SDLK_h) view.shadows = !view.shadows;
                if (key == SDLK_b) view.bloom = !view.bloom;
                if (key == SDLK_g) view.studio = !view.studio;
                if (key == SDLK_g || key == SDLK_f) {
                    view.yaw = defaults.yaw;
                    view.pitch = view.studio ? .52f : View{}.pitch;
                    view.panX = view.panY = 0;
                    view.zoom = 1;
                }
                if (key == SDLK_x) {
                    view.facets = view.facets >= 10 || !view.facets ? 4 : view.facets+1;
                    models.gem = crystal(view.facets);
                }
                if (key == SDLK_u) view.gemLift = std::min(.8f,view.gemLift+.1f);
                if (key == SDLK_y) view.gemLift = std::max(0.f,view.gemLift-.1f);
                if (key == SDLK_COMMA) view.gemYaw -= pi/12;
                if (key == SDLK_PERIOD) view.gemYaw += pi/12;
                if (key == SDLK_LEFTBRACKET) view.gemScale = std::max(.5f,view.gemScale-.1f);
                if (key == SDLK_RIGHTBRACKET) view.gemScale = std::min(1.6f,view.gemScale+.1f);
                view.lightX = std::clamp(view.lightX,-8.f,8.f);
                view.zoom = std::clamp(view.zoom,.4f,3.f);
                view.pitch = std::clamp(view.pitch,.28f,1.56f);
                view.strength = std::clamp(view.strength,0.f,4.f);
            } else if (key == SDLK_q || key == SDLK_e) select(chapter+(key == SDLK_q ? -1 : 1),false);
            else if (key == SDLK_r || (key == SDLK_RETURN && game.gameOver())) {
                select(chapter,false);
                playSeconds = 0.f;
            } else if (!game.gameOver()) {
                const State before = game.state;
                const bool undo = key == SDLK_z || key == SDLK_BACKSPACE;
                if (docking && now-changed < animationDuration(previous,before) && !undo) continue;
                char action = 0;
                if (key == SDLK_f || (key == SDLK_RETURN && game.level.fold.enabled)) action = 'F';
                if (key == SDLK_UP || key == SDLK_w) action = 'U';
                if (key == SDLK_DOWN || key == SDLK_s) action = 'D';
                if (key == SDLK_LEFT || key == SDLK_a) action = 'L';
                if (key == SDLK_RIGHT || key == SDLK_d) action = 'R';
                if (!action && !undo) continue;
                 const Level beforeLevel = game.current();
                const Signals beforeSignals = evaluate(beforeLevel,before);
                const int oldCoins = game.coinCount;
                bool moved = undo ? game.undo() : (action == 'F' ? game.foldRoom() : game.move(action));
                if (!moved) {
                    if (action == 'F') flash("ROTATION BLOCKED",now);
                    Cell delta{};
                    if (action == 'U') delta = {0,-1};
                    if (action == 'D') delta = {0,1};
                    if (action == 'L') delta = {-1,0};
                    if (action == 'R') delta = {1,0};
                    if (!(delta == Cell{})) overlay.blocked = before.hero+delta;
                    if (action) sound(Cue::blocked);
                    overlay.bump = .14f;
                    continue;
                }
                overlay.blocked.reset();
                if (undo) { if (!actions.empty()) actions.pop_back(); }
                else actions += action;
                previous = before;
                changed = now;
                docking = previous.fold != game.state.fold;
                const Signals afterSignals = evaluate(game.current(),game.state);
                if (docking) sound(Cue::rotate);
                else if (game.won()) sound(Cue::clear);
                else if (!beforeSignals.open() && afterSignals.open()) sound(Cue::gate);
                else if (beforeSignals.active != afterSignals.active) sound(Cue::seal);
                else if (game.coinCount > oldCoins) sound(Cue::coin);
                else sound(animationDuration(before,game.state) > .12f ? Cue::push : Cue::step);
                if (game.won() && !game.gameOver() && persist) save.cleared[chapter] = true;
                attempt.emplace_back(game,animationDuration(before,game.state));
                patrolSampleTime = 0.f;
                saveGame();
            }
        }
        overlay.bump = std::max(0.f,overlay.bump-dt);
        if (!running) break;
        if (docking && overlay.screen == Screen::play && now-changed >= animationDuration(previous,game.state)) {
            docking = false;
            sound(Cue::dock);
        }
        if (!recording && !benchmark && focused && overlay.screen == Screen::play
            && !view.lab && !docking && !game.gameOver() && !game.won()) {
            game.tick(playSeconds);
            float portion = std::clamp((now-changed)/animationDuration(previous,game.state),0.f,1.f);
            float heroProgress = portion*portion*(3-2*portion);
            bool damaged = game.touchGuard(previous,heroProgress);
            if (damaged) {
                flash("HIT / HP "+std::to_string(game.health)+"/"+std::to_string(Game::maxHealth),now);
                sound(game.gameOver() ? Cue::caught : Cue::hit);
            }
            // Capture patrol movement even during a stationary player's turn.
            if (!game.guards.empty()) {
                patrolSampleTime += playSeconds;
                if (damaged || (portion >= 1.f && patrolSampleTime >= .20f)) {
                    attempt.emplace_back(game,std::max(.05f,patrolSampleTime));
                    patrolSampleTime = 0.f;
                }
            }
        }
        if (overlay.screen == Screen::replay && !overlay.replayPaused) {
            float seconds = dt*rates[replayRate];
            float& position = overlay.replayPosition;
            while (seconds > 0 && position < overlay.replayEnd) {
                int next = int(position)+1;
                float duration = std::max(.05f,film[next].duration);
                float untilNext = (next-position)*duration;
                if (seconds < untilNext) { position += seconds/duration; break; }
                position = float(next);
                seconds -= untilNext;
            }
            if (position >= overlay.replayEnd) overlay.replayPaused = true;
        }
        if (overlay.screen == Screen::stages) overlay.cursor = stageCursor;
        if (overlay.screen == Screen::solutions) overlay.cursor = solutionCursor;
        overlay.replaySpeed = rates[replayRate];
        const Game* displayed = &game;
        const State* prior = &previous;
        std::vector<GuardPose> replayPreviousGuards;
        size_t steps = game.history.size();
        int sceneChapter = chapter;
        float portion = std::clamp((now-changed)/animationDuration(previous,game.state),0.f,1.f);
        if (overlay.screen == Screen::replay) {
            int index = int(std::ceil(overlay.replayPosition));
            float phase = overlay.replayPosition-std::floor(overlay.replayPosition);
            portion = phase > 0 ? phase : 1.f;
            int from = phase > 0 ? index-1 : index;
            prior = &film[from].state;
            if (from != index) {
                film[from].apply(replayGame);
                for (size_t guard = 0; guard < replayGame.guards.size(); ++guard)
                    replayPreviousGuards.push_back(replayGame.guardPose(guard));
            }
            film[index].apply(replayGame);
            displayed = &replayGame;
            steps = film[index].steps;
            sceneChapter = replayChapter;
        }
        int width, height;
        SDL_GL_GetDrawableSize(window,&width,&height);
        if (width < 1 || height < 1) { SDL_Delay(20); continue; }
        float progress = portion*portion*(3-2*portion);
        overlay.animationPhase = progress;
        float sceneTime = recording || benchmark ? 1.f : now;
        if (overlay.screen == Screen::replay)
            sceneTime = 1.f+overlay.replayPosition*.36f;
        if (recording || benchmark) frameMs = 0;
        auto begin = SDL_GetPerformanceCounter();
        const View& displayedView = overlay.screen == Screen::replay ? replayView : view;
        draw(models,{*displayed,*prior,displayedView,sceneChapter,count,width,height,sceneTime,progress,frameMs,handheld,
                     now < expires ? notice : "",overlay,steps,replayPreviousGuards});
        if (benchmark) {
            finishFrame();
            double ms = 1000.0*(SDL_GetPerformanceCounter()-begin)/SDL_GetPerformanceFrequency();
            if (warmup > 0) --warmup;
            else samples.push_back(ms);
            if (int(samples.size()) >= benchmark) {
                std::sort(samples.begin(),samples.end());
                std::cout << width << "x" << height << " frames=" << benchmark
                          << " draw_ms median=" << samples[(benchmark-1)/2]
                          << " p95=" << samples[(95*benchmark-1)/100] << std::endl;
                running = false;
            }
        }
        if (snap) {
            std::string path = recording ? "preview-"+std::to_string(chapter+1)+".bmp" :
                                           "fold-"+std::to_string(start)+".bmp";
            capture(path,width,height);
            std::cout << "Saved " << path << " steps=" << game.history.size() << " won=" << game.won() << std::endl;
            snap = false;
        }
        SDL_GL_SwapWindow(window);
        if (recording && !benchmark) running = false;
        Uint32 elapsed = SDL_GetTicks()-start;
        Uint32 interval = handheld ? 33 : 16;
        if (!benchmark && elapsed < interval) SDL_Delay(interval-elapsed);
    }
    if (pad) SDL_GameControllerClose(pad);
    if (raw) SDL_JoystickClose(raw);
    closeRenderer();
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    audio.reset();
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
