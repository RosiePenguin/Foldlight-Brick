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
    auto signals = evaluate(frame.game.current(),frame.game.state);
    unsigned white = 0xfff4df;
    float pad = 8*unit;
    rect(pad,pad,2*unit,17*unit,style.trim);
    label("0"+std::to_string(frame.chapter+1)+" / "+frame.game.level.title,pad+6*unit,pad,unit,white);
    auto steps = "STEPS "+std::to_string(frame.game.history.size());
    auto health = "HP "+std::to_string(frame.game.health)+"/"+std::to_string(Game::maxHealth);
    auto goal = signals.open() ? std::string("GATE OPEN") :
                "LOCK "+std::to_string(signals.active)+"/"+std::to_string(signals.total);
    float hintLeft = pad+6*unit;
    float hintRight = width-pad-goal.size()*unit*6-4*unit;
    float hintSize = std::min(unit,std::max(.1f,hintRight-hintLeft)/
                                  std::max(6.f,6.f*frame.game.level.hint.size()));
    label(frame.game.level.hint,hintLeft,pad+10*unit,hintSize,style.trim);
    label(health,pad+6*unit,pad+20*unit,unit,frame.game.invulnerable > 0 ? style.hot : white);
    if (frame.game.level.coinsEnabled) {
        auto coins = "COINS "+std::to_string(frame.game.coinCount);
        label(coins,pad+6*unit,pad+30*unit,unit,0xffd36b);
    }
    label(steps,width-pad-steps.size()*unit*6,pad,unit,white);
    label(goal,width-pad-goal.size()*unit*6,pad+10*unit,unit,signals.open() ? style.signal : style.trim);
    std::string help = frame.handheld ? "B UNDO   X RESET   Y VIEW   L/R STAGE" :
                                          "Z UNDO   R RESET   TAB VIEW   Q/E STAGE";
    if (frame.game.level.fold.enabled && !frame.view.lab && !frame.game.won())
        help = frame.handheld ? "DPAD MOVE   A ROTATE   B UNDO   X RESET" :
                               "ARROWS/WASD MOVE   F ROTATE 90   Z UNDO   R RESET";
    if (frame.view.lab) help = frame.handheld ? "PAD ORBIT   L/R ZOOM   A LIGHT   Y BACK" :
                                                 "ARROWS ORBIT   WASD PAN   Q/E ZOOM   F FIT";
    if (frame.game.won()) help = frame.handheld ? "CLEAR / A NEXT" : "CLEAR / ENTER NEXT";
    if (!frame.notice.empty()) help = frame.notice;
    if (frame.game.gameOver()) help = "GAME OVER / PRESS R TO RESTART";
    float size = std::min(unit,width/(6*help.size()+8));
    label(help,(width-help.size()*6*size)*.5f,height-15*unit,size,frame.game.won() ? style.signal : white);
    if (frame.game.gameOver()) {
        float panelWide = std::min(width-4*pad,116*unit);
        float panelTall = 44*unit;
        float left = (width-panelWide)*.5f, top = (height-panelTall)*.5f;
        rect(left,top,panelWide,panelTall,style.hot);
        rect(left+unit,top+unit,panelWide-2*unit,panelTall-2*unit,0x12121b);
        float titleSize = std::min(2*unit,panelWide/(6*9+4));
        float restartSize = std::min(unit,panelWide/(6*18+4));
        label("GAME OVER",(width-9*6*titleSize)*.5f,top+8*unit,titleSize,style.hot);
        label("PRESS R TO RESTART",(width-18*6*restartSize)*.5f,top+27*unit,restartSize,white);
    }
}
}
