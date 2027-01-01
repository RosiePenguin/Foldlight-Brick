#include "render.hpp"
#include <algorithm>
#include <cctype>

namespace fold {
static const char* glyph(char letter) {
    static const char* rows[] = {
        "699F999","E99E99E","7888887","E99999E","F88E88F","F88E888","788B997",
        "999F999","7222227","1111196","99ACA99","888888F","9FF9999","9DDDBB9",
        "6999996","E99E888","69999B7","E99EA99","788611E","F222222","9999996",
        "9999952","9999FF9","9952599","9952222","F11248F",
        "6999996","2622227","691248F","E11611E","99F1111","F88E11E","688E996",
        "F112444","6996996","6997116"
    };
    if (letter >= 'A' && letter <= 'Z') return rows[letter-'A'];
    if (letter >= '0' && letter <= '9') return rows[26+letter-'0'];
    if (letter == '/') return "1122448";
    if (letter == '-') return "000F000";
    if (letter == '.') return "0000066";
    return "0000000";
}

void buildHud(Batch& batch, const Frame& frame) {
    Palette style = palette(frame.chapter);
    float width = frame.width, height = frame.height;
    float unit = std::max(1.f,std::floor(std::min(width/280.f,height/208.f)));
    auto rect = [&](float left, float top, float wide, float tall, unsigned color) {
        Vec tint{(color>>16)/255.f,((color>>8)&255)/255.f,(color&255)/255.f};
        Vec corner{2*left/width-1,1-2*top/height,0};
        Vec across{2*wide/width,0,0}, down{0,-2*tall/height,0};
        for (Vec point : {corner,corner+across,corner+down,corner+across,corner+down,corner+across+down})
            batch.push_back({point,{},tint,0});
    };
    auto label = [&](std::string content,float left,float top,float size,unsigned color) {
        for (char letter : content) {
            auto font = glyph(char(std::toupper(static_cast<unsigned char>(letter))));
            for (int row = 0; row < 7; ++row) {
                int mask = font[row] >= 'A' ? font[row]-'A'+10 : font[row]-'0';
                for (int col = 0; col < 4; ++col)
                    if (mask & (8>>col)) rect(left+col*size,top+row*size,size,size,color);
            }
            left += size*6;
        }
    };
    const View& view = frame.view;
    constexpr unsigned white = 0xfff4df, ink = 0x0b1020;
    float pad = 8*unit;
    float small = std::max(1.f,std::floor(unit*.8f));
    auto fitted = [&](const std::string& text,float left,float top,float space,float size,unsigned tint) {
        label(text,left,top,std::min(size,space/(6*text.size())),tint);
    };
    auto centered = [&](const std::string& text, float top, float size, unsigned tint) {
        size = std::min(size,(width-2*pad)/(6*text.size()));
        label(text,(width-text.size()*6*size)*.5f,top,size,tint);
    };
    auto number = [](float value) {
        int tenths = int(std::round(std::abs(value)*10));
        return (value < 0 ? "-" : "")+std::to_string(tenths/10)+"."+std::to_string(tenths%10);
    };
    constexpr unsigned panel = 0x1c1933;
    auto ribbon = [&](float left, float top, float wide, float tall, unsigned fill) {
        float cut = 2*unit;
        rect(left+cut,top,wide-2*cut,tall,fill);
        rect(left,top+cut,cut,tall-2*cut,fill);
        rect(left+wide-cut,top+cut,cut,tall-2*cut,fill);
    };
    auto stageNumber = [](int index) {
        return std::string(index < 9 ? "0" : "")+std::to_string(index+1);
    };
    const Overlay& ui = frame.overlay;
    if (ui.screen == Screen::menu || ui.screen == Screen::stages || ui.screen == Screen::controls
        || ui.screen == Screen::solutions) {
        float left = std::max(10.f*unit,(width-262*unit)*.5f);
        float wide = width-2*left;
        float top = std::max(6.f*unit,(height-176*unit)*.5f);
        ribbon(left,top,wide,172*unit,panel);
        rect(left+3*unit,top+3*unit,wide-6*unit,unit,style.trim);
        if (ui.screen == Screen::menu) {
            centered("FOLDLIGHT",top+13*unit,2.45f*unit,white);
            int completed = ui.cleared ? int(std::count(ui.cleared->begin(),ui.cleared->end(),true)) : 0;
            centered(std::to_string(completed)+"/"+std::to_string(frame.count)+" ISLANDS CLEARED",
                     top+36*unit,unit,style.trim);
            std::string options[] = {"CONTINUE   "+stageNumber(ui.resume),"SELECT ISLAND",
                                     "HOW TO PLAY","REFERENCE SOLUTIONS","QUIT"};
            for (int index = 0; index < 5; ++index) {
                bool active = index == ui.cursor;
                float y = top+(54+19*index)*unit;
                if (active) ribbon(left+18*unit,y-4*unit,wide-36*unit,15*unit,style.trim);
                centered(options[index],y,unit,active ? ink : white);
            }
            centered(frame.handheld ? "DPAD SELECT   A OPEN" : "UP/DOWN SELECT   ENTER OPEN",
                     top+154*unit,small,style.signal);
        } else if (ui.screen == Screen::stages && ui.levels && ui.cleared) {
            centered("SELECT ISLAND",top+13*unit,1.65f*unit,white);
            const Level& chosen = ui.levels->at(ui.cursor);
            std::string title = stageNumber(ui.cursor)+" / "+chosen.title;
            if (!chosen.guards.empty()) title += " / PATROL";
            centered(title,top+31*unit,unit,style.trim);
            constexpr int columns = 5;
            constexpr int entries = columns*5;
            int page = ui.cursor/entries*entries;
            float stride = std::min(wide/5.9f,37.f*unit);
            for (int index = page; index < frame.count && index < page+entries; ++index) {
                int slot = index-page;
                float x = (width-stride*columns)*.5f+stride*(slot%columns);
                float y = top+(49+18*(slot/columns))*unit;
                bool active = index == ui.cursor;
                bool cleared = ui.cleared->at(index);
                ribbon(x,y,stride-3*unit,14*unit,active ? style.trim : (cleared ? 0x236a64 : 0x353053));
                label(stageNumber(index),x+3*unit,y+3*unit,unit,active ? ink : white);
                if (cleared) rect(x+stride-9*unit,y+5*unit,3*unit,4*unit,active ? ink : style.signal);
            }
            centered(frame.handheld ? "A PLAY   B BACK" : "ENTER PLAY   ESC BACK",top+154*unit,small,style.signal);
        } else if (ui.screen == Screen::solutions) {
            centered("REFERENCE SOLUTIONS",top+13*unit,1.65f*unit,white);
            centered("PUZZLE ONLY / GUARDS AND COINS HIDDEN",top+31*unit,small,style.trim);
            constexpr int rows = 6;
            int pageStart = (ui.cursor/rows)*rows;
            int pageEnd = std::min(pageStart+rows,int(ui.solutionStages.size()));
            for (int index = pageStart; index < pageEnd; ++index) {
                int stage = ui.solutionStages[index];
                const Level& level = ui.levels->at(stage);
                float y = top+(48+16*(index-pageStart))*unit;
                bool selected = index == ui.cursor;
                if (selected) ribbon(left+16*unit,y-3*unit,wide-32*unit,13*unit,style.trim);
                fitted(stageNumber(stage)+"   "+level.title,left+24*unit,y,wide-103*unit,unit,
                       selected ? ink : white);
                label(std::to_string(level.solution.size())+" STEPS",left+wide-73*unit,y,
                      small,selected ? ink : style.signal);
            }
            centered(frame.handheld ? "UP/DOWN SELECT   A OPEN   B BACK"
                                     : "UP/DOWN SELECT   ENTER OPEN   ESC BACK",
                     top+154*unit,small,style.signal);
        } else {
            centered("HOW TO PLAY",top+13*unit,1.7f*unit,white);
            const char* keyboard[] = {"ARROWS / WASD   MOVE AND PUSH", "F   ROTATE PLATFORM",
                                      "Z   UNDO     R   RESTART", "TAB   VIEW     F12   SCREENSHOT",
                                      "F9   REPLAY   ESC   MENU"};
            const char* controller[] = {"DPAD   MOVE AND PUSH", "A   ROTATE PLATFORM",
                                        "B   UNDO     X   RESTART", "Y   VIEW     START   SCREENSHOT",
                                        "SELECT   MENU"};
            for (int index = 0; index < 5; ++index)
                centered((frame.handheld ? controller : keyboard)[index],top+(37+15*index)*unit,unit,white);
            centered("PATROL GUARDS / COINS",top+119*unit,unit,style.trim);
            centered("AVOID GUARDS / THREE HITS END THE RUN",top+133*unit,small,white);
            centered(frame.handheld ? "A / B BACK" : "ENTER / ESC BACK",top+154*unit,small,style.signal);
        }
        if (!frame.notice.empty()) centered(frame.notice,height-11*unit,small,style.signal);
        return;
    }
    if (ui.screen == Screen::replay) {
        auto signals = evaluate(frame.game.current(),frame.game.state);
        bool rotating = frame.game.state.fold != frame.previous.fold;
        int quarter = (frame.game.state.fold-frame.previous.fold+4)%4;
        if (quarter == 3) quarter = -1;
        int degrees = (int(std::round(90.f*(frame.previous.fold+quarter*ui.animationPhase)))+360)%360;
        std::string state = ui.replayPaused ? "PAUSED" : "PLAYING";
        ribbon(pad,6*unit,width-2*pad,23*unit,panel);
        std::string heading = ui.referenceReplay ? "SOLUTION "+stageNumber(frame.chapter)+" / " : "REPLAY / ";
        centered(heading+frame.game.level.title,10*unit,unit,white);
        std::string readout = state+"   "+number(ui.replaySpeed)+"X";
        if (frame.game.level.fold.enabled) readout += "   ISLAND "+std::to_string(degrees)+" DEG";
        if (!ui.referenceReplay && !frame.game.guards.empty())
            readout += "   HP "+std::to_string(frame.game.health);
        if (!ui.referenceReplay && frame.game.level.coinsEnabled)
            readout += "   COINS "+std::to_string(frame.game.coinCount);
        if (ui.inspect) {
            readout += "   RECEIVERS "+std::to_string(signals.lit.size());
            if (rotating && ui.animationPhase < .93f) readout += " / ROTATING";
        }
        centered(readout,20*unit,small,style.signal);
        if (ui.referenceReplay) {
            const auto& solution = frame.game.level.solution;
            auto completed = std::min(size_t(ui.replayPosition),solution.size());
            std::string step = "STEP "+std::to_string(completed)+"/"+std::to_string(solution.size());
            if (completed == solution.size()) step += "   CLEAR";
            else {
                const char* direction = "";
                switch (solution[completed]) {
                    case 'U': direction = "UP"; break;
                    case 'D': direction = "DOWN"; break;
                    case 'L': direction = "LEFT"; break;
                    case 'R': direction = "RIGHT"; break;
                    case 'F': direction = frame.handheld ? "A ROTATE" : "F ROTATE"; break;
                }
                step += std::string("   NEXT ")+direction;
            }
            ribbon(pad,31*unit,width-2*pad,13*unit,panel);
            centered(step,34*unit,unit,white);
        }
        float bar = std::max(1.f,width-4*pad);
        rect(2*pad,height-33*unit,bar,2*unit,0x514667);
        if (ui.replayEnd > 0)
            rect(2*pad,height-33*unit,bar*ui.replayPosition/ui.replayEnd,2*unit,style.trim);
        ribbon(pad,height-27*unit,width-2*pad,22*unit,panel);
        if (ui.inspect) {
            centered(frame.handheld ? "DPAD ORBIT   Y BACK TO TIMELINE" : "ARROWS ORBIT   F FIT   TAB TIMELINE",
                     height-24*unit,small,white);
        } else {
            centered(frame.handheld ? "A PLAY / PAUSE   LEFT/RIGHT STEP   UP/DOWN SCRUB"
                                     : "ENTER PLAY / PAUSE   LEFT/RIGHT STEP   UP/DOWN SCRUB",
                     height-24*unit,small,white);
        }
        centered(frame.handheld ? "L/R SPEED   Y INSPECT   B BACK" : "Q/E SPEED   TAB INSPECT   ESC BACK",
                 height-14*unit,small,style.trim);
        return;
    }
    std::string help;
    if (view.lab) {
        const char* materials[] = {"OAK","GLAZE","ALLOY"};
        const char* lights[] = {"AMBER","ICE","ROSE"};
        std::string mode = view.studio ? "GEM STUDIO" : "SCENE LAB";
        if (view.normalViz) mode += " / NORMALS";
        if (view.wire) mode += " / WIRE";
        std::string stats = view.facets ? std::to_string(view.facets)+" SIDES" : "OBJ";
        if (frame.frameMs > 0) stats += "   "+number(frame.frameMs)+" MS";
        fitted(mode,pad,pad,width-132*unit,unit,white);
        label(stats,width-pad-stats.size()*6*small,pad,small,style.signal);
        std::string settings = std::string(materials[view.material])+"  UV "+std::to_string(view.texture)
            +"  "+lights[view.lightColor]+" "+number(view.strength)+"  X "+number(view.lightX);
        if (!view.normalViz && !view.wire) {
            settings += view.shadows && shadowAvailable() ? "  SHADOW ON" : "  SHADOW OFF";
            settings += view.bloom ? "  GLOW ON" : "  GLOW OFF";
        }
        fitted(settings,pad,pad+10*unit,width-2*pad,small,style.trim);
        if (frame.handheld) help = "PAD ORBIT   L/R ZOOM   A LIGHT   Y BACK";
        else {
            centered(view.studio ? "X SIDES   Y/U LIFT   O/I OBJ   N NORMALS   V WIRE   G SCENE"
                                 : "G STUDIO   M MATERIAL   T UV   H SHADOW   B GLOW   N NORMALS",
                     height-22*unit,small,style.trim);
            help = "ARROWS ORBIT   WASD PAN   Q/E ZOOM   F FIT   TAB BACK";
        }
    } else {
        auto signals = evaluate(frame.game.current(),frame.game.state);
        auto stage = std::string(frame.chapter < 9 ? "0" : "")+std::to_string(frame.chapter+1);
        auto steps = "STEPS "+std::to_string(frame.steps);
        auto goal = signals.open() ? std::string("GATE OPEN") :
                    "LOCK "+std::to_string(signals.active)+"/"+std::to_string(signals.total);
        constexpr const char* places[] = {"MAPLE SHRINE","TIDAL ORRERY","CLOVER MILL","LANTERN SKY"};
        float right = width-pad-61*unit;
        ribbon(pad,5*unit,right-pad-4*unit,23*unit,panel);
        ribbon(right,5*unit,61*unit,23*unit,panel);
        ribbon(pad+3*unit,8*unit,17*unit,17*unit,style.trim);
        label(stage,pad+6*unit,13*unit,unit,ink);
        float left = pad+24*unit;
        float room = std::max(1.f,right-left-7*unit);
        std::string title = std::string(places[theme(frame.chapter)])+" / "+frame.game.level.title;
        fitted(title,left,9*unit,room,unit,white);
        if (frame.chapter != 0) {
            fitted(frame.game.level.hint,left,19*unit,room,small,style.trim);
        }
        fitted(steps,right+4*unit,9*unit,52*unit,small,white);
        fitted(goal,right+4*unit,19*unit,52*unit,small,signals.open() ? style.signal : style.trim);
        float spacing = std::min(5.f*unit,15.f*unit/std::max(1,signals.total));
        for (int index = 0; index < signals.total; ++index) {
            float position = width-pad-4*unit-(index+1)*spacing;
            unsigned color = index < signals.active ? style.signal : 0x686081;
            rect(position,10*unit,.76f*spacing,.76f*spacing,color);
        }
        help = frame.handheld ? "B UNDO   X RESET   Y VIEW   L/R STAGE" :
                                "Z UNDO    R RESET    TAB LAB    Q/E STAGE";
        if (frame.game.level.fold.enabled)
            help = frame.handheld ? "PAD MOVE   A ROTATE   B UNDO   X RESET" :
                                   "F ROTATE    Z UNDO    R RESET    TAB LAB";
        if (frame.game.gameOver()) {
            float wide = std::min(width-2*pad,166*unit);
            float top = height*.72f;
            ribbon((width-wide)*.5f,top,wide,27*unit,0x6a2547);
            centered("GAME OVER",top+4*unit,1.6f*unit,white);
            centered(frame.handheld ? "A / X RETRY" : "ENTER / R RETRY",top+17*unit,small,white);
            help = frame.handheld ? "SELECT MENU" : "ESC MENU";
        } else if (frame.game.won()) {
            unsigned confetti[] = {style.trim,style.signal,white,0xff6281};
            for (int index = 0; index < 52; ++index) {
                float phase = frame.time*(.14f+.02f*(index%5))+index*.38197f;
                float fall = phase-std::floor(phase);
                float across = (index*71%101)*.01f+.034f*std::sin(frame.time*2+index);
                float spin = std::abs(std::sin(frame.time*5+index));
                rect(across*width,31*unit+fall*(height-54*unit),
                     unit*(.5f+1.4f*spin),unit*(3.f-2.f*spin),confetti[index%4]);
            }
            float banner = std::min(width-2*pad,152*unit);
            float top = height*.72f;
            ribbon((width-banner)*.5f,top,banner,25*unit,style.trim);
            ribbon((width-banner)*.5f+unit,top+unit,banner-2*unit,23*unit,panel);
            centered(frame.chapter+1 == frame.count ? "JOURNEY COMPLETE" : "ISLAND CLEAR",
                     top+5*unit,std::min(2*unit,banner/108),white);
            help = frame.handheld ? "A NEXT     B UNDO" : "ENTER NEXT     Z UNDO";
        }
        if (!frame.game.guards.empty() || frame.game.level.coinsEnabled) {
            float panelWidth = 94*unit;
            ribbon(pad,31*unit,panelWidth,13*unit,panel);
            label("HP",pad+4*unit,34*unit,small,white);
            for (int heart = 0; heart < Game::maxHealth; ++heart) {
                unsigned color = heart < frame.game.health ? 0xff6980 : 0x686081;
                float x = pad+(16+8*heart)*unit, y = 35*unit;
                rect(x,y,2*unit,2*unit,color);
                rect(x+3*unit,y,2*unit,2*unit,color);
                rect(x,y+2*unit,5*unit,2*unit,color);
                rect(x+unit,y+4*unit,3*unit,unit,color);
                rect(x+2*unit,y+5*unit,unit,unit,color);
            }
            if (frame.game.level.coinsEnabled)
                fitted("COINS "+std::to_string(frame.game.coinCount)+"/"+
                    std::to_string(frame.game.coins.size()),pad+43*unit,34*unit,47*unit,small,0xffd36b);
        }
        if (frame.game.level.hasLightSeals) {
            float x = width-pad;
            auto sealStatus = [&](const char* name, int count, int total, unsigned color) {
                if (!total) return;
                x -= 51*unit;
                ribbon(x,31*unit,51*unit,13*unit,panel);
                fitted(std::string(name)+" "+std::to_string(count)+"/"+std::to_string(total),
                       x+4*unit,34*unit,43*unit,small,count == total ? style.signal : color);
                x -= 3*unit;
            };
            sealStatus("SUN",signals.litSuns,signals.suns,0xffc33c);
            sealStatus("MOON",signals.shadedMoons,signals.moons,0xe1d5ff);
        }
        float footer = std::min(width-2*pad,help.size()*6*small+16*unit);
        ribbon((width-footer)*.5f,height-16*unit,footer,13*unit,panel);
    }
    if (!frame.notice.empty() && !frame.game.gameOver()) help = frame.notice;
    centered(help,height-12*unit,small,frame.game.won() ? style.signal : white);
}
}
