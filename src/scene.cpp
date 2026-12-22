#include "render.hpp"
#include <algorithm>

namespace fold {
Palette palette(int chapter) {
    constexpr Palette themes[] = {
        {0x201928,0xa5674e,0x623d48,0xf9ac50,0xff7133,0x52ebbe},
        {0x0b132a,0x395585,0x23335e,0x64ddec,0xff487c,0x5fffc0},
        {0x102929,0x418075,0x25524c,0xffcc6b,0xda633d,0x96ffaf},
        {0x383254,0xb486a7,0x73568c,0xffddab,0xeb7797,0x80efe6}
    };
    return themes[chapter%4];
}

static Vec rgb(unsigned color) {
    return {(color>>16)/255.f,((color>>8)&255)/255.f,(color&255)/255.f};
}
static Vec mix(Vec from, Vec to, float amount) {
    return from + (to-from)*amount;
}

void buildScene(Batch& batch, const Geometry& models, const Frame& frame) {
    const auto& state = frame.game.state;
    Level level = foldedLevel(frame.game.level,state.fold);
    Level previousLevel = foldedLevel(frame.game.level,frame.previous.fold);
    auto signals = evaluate(level,state);
    auto previous = evaluate(previousLevel,frame.previous);
    Palette style = palette(frame.chapter);
    auto pairColor = [](char type) -> unsigned {
        if (type == '1' || type == 'a') return 0xf2a65a;
        if (type == '2' || type == 'b') return 0x62d9e8;
        return 0xe57bb5;
    };
    const unsigned ink = 0x272337, ivory = 0xffefd4;
    float time = frame.time, progress = frame.progress;
    Batch room;
    Batch* output = &batch;
    auto location = [&](Cell tile) -> Vec {
        return {tile.col - (level.width()-1)*.5f,0,tile.row - (level.height()-1)*.5f};
    };
    auto put = [&](const Mesh& mesh, Vec center, Vec size, unsigned color, float angle=0,
                   float material=0, float slope=0) {
        float cosine = std::cos(angle), sine = std::sin(angle);
        float lift = std::sin(slope), span = std::cos(slope);
        auto world = [&](Vec point) {
            float horizontal = point.x*size.x*span - point.y*size.y*lift;
            float vertical = point.x*size.x*lift + point.y*size.y*span;
            return center + Vec{cosine*horizontal+sine*point.z*size.z,vertical,
                                -sine*horizontal+cosine*point.z*size.z};
        };
        Vec tint = rgb(color);
        for (auto& triangle : mesh) {
            Vec first = world(triangle.first), second = world(triangle.second), third = world(triangle.third);
            Vec face = normal(second-first,third-first);
            for (Vec point : {first,second,third}) output->push_back({point,face,tint,material});
        }
    };
    auto block = [&](Vec pos, Vec size, unsigned color, float angle=0, float effect=0) {
        put(models.block,pos,size,color,angle,effect);
    };
    for (int row = 0; row < level.height(); ++row)
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col,row};
            output = level.inFold(tile) ? &room : &batch;
            char type = level.at(tile);
            Vec pos = location(tile);
            if (level.fold.enabled && level.inFold(tile)) {
                unsigned rim = style.signal;
                if (!level.inFold(tile+Cell{-1,0}))
                    block(pos+Vec{-.475f,.025f,0},{.055f,.05f,.94f},rim,0,.65f);
                if (!level.inFold(tile+Cell{1,0}))
                    block(pos+Vec{.475f,.025f,0},{.055f,.05f,.94f},rim,0,.65f);
                if (!level.inFold(tile+Cell{0,-1}))
                    block(pos+Vec{0,.025f,-.475f},{.94f,.05f,.055f},rim,0,.65f);
                if (!level.inFold(tile+Cell{0,1}))
                    block(pos+Vec{0,.025f,.475f},{.94f,.05f,.055f},rim,0,.65f);
            }
            if (type == '~') continue;
            if (type == '=') {
                float amount = previous.bridge + (int(signals.bridge)-int(previous.bridge))*progress;
                float angle = (1-amount)*1.48f;
                for (float side : {-1.f,1.f}) {
                    Vec pivot{side*(.5f-.245f*std::cos(angle)),-.075f-.245f*std::sin(angle),0};
                    put(models.block,pos+pivot,{.49f,.15f,.94f},style.signal,0,.25f,side*angle);
                }
                continue;
            }
            block(pos+Vec{0,-.29f,0},{.997f,.43f,.997f},ink);
            if (type == '#') {
                float height = (row > 0 && row < level.height()-1 && col > 0 && col < level.width()-1) ? .63f : .3f;
                if (row == 0 && col%2 == 0) height += .13f;
                block(pos+Vec{0,height*.5f-.06f,0},{.99f,height+.06f,.99f},style.wall);
                block(pos+Vec{0,height,0},{.95f,.105f,.95f},style.wall);
                if (row == 0 && (col == 1 || col == level.width()-2)) {
                    Vec lamp = pos+Vec{0,height+.1f,0};
                    put(models.hex,lamp,{.48f,.26f,.48f},ink);
                    put(models.post,lamp+Vec{0,.15f,0},{.32f,.1f,.32f},style.trim);
                    float flicker = .07f*std::sin(time*5+col);
                    put(frame.chapter == 0 ? models.cone : models.gem,lamp+Vec{0,.45f,0},
                        {.36f,.63f+flicker,.36f},style.hot,time,1);
                }
                if (frame.chapter%4 == 3 && row == level.height()-1 && col%2 == 0)
                    put(models.base,pos+Vec{0,height+.13f,0},{.7f,.18f,.7f},style.trim,pi/4);
                continue;
            }
            block(pos + Vec{0,-.06f,0},{.965f,.12f,.965f},style.floor,0,-1);
            if (type == 's' || type == 'p') {
                bool pressed = state.boxAt(tile) >= 0;
                unsigned rim = pressed ? style.signal : style.trim;
                float angle = type == 's' ? pi/4 : 0;
                float scale = type == 's' ? .69f : .92f;
                block(pos+Vec{0,.02f,0},{scale,.045f,scale},rim,angle,.85f);
                block(pos+Vec{0,.049f,0},{scale*.72f,.025f,scale*.72f},ink,angle);
                put(type == 's' ? models.base : models.post,pos+Vec{0,.066f,0},{.32f,.04f,.32f},rim,0,.8f);
            }
            if (type == 'a' || type == 'b' || type == 'c') {
                int index = state.boxAt(tile);
                char wanted = char('1' + (type-'a'));
                bool matched = index >= 0 && state.boxes[index].kind == wanted;
                unsigned rim = matched ? style.signal : (index >= 0 ? style.hot : pairColor(type));
                float angle = 0;
                block(pos+Vec{0,.02f,0},{.8f,.045f,.8f},rim,angle,.85f);
                block(pos+Vec{0,.049f,0},{.56f,.025f,.56f},ink,angle);
                const Mesh& mark = type == 'a' ? models.post : (type == 'b' ? models.base : models.hex);
                put(mark,pos+Vec{0,.07f,0},{.34f,.05f,.34f},rim,0,.8f);
            }
            if (type == ':') {
                unsigned glass = 0x8fe8ff;
                for (float sideX : {-.36f,.36f})
                    for (float sideZ : {-.36f,.36f})
                        block(pos+Vec{sideX,.42f,sideZ},{.075f,.84f,.075f},glass,0,.55f);
                block(pos+Vec{0,.82f,0},{.82f,.075f,.82f},glass,0,.55f);
                block(pos+Vec{0,.06f,0},{.82f,.06f,.82f},style.trim,0,.35f);
            }
            if (type == '*') {
                put(models.hex,pos+Vec{0,.18f,0},{.82f,.32f,.82f},ink);
                put(models.gem,pos+Vec{0,.62f,0},{.58f,.72f,.58f},style.hot,time,1);
                block(pos+Vec{0,.4f,0},{.82f,.08f,.12f},style.trim,0,.8f);
                block(pos+Vec{0,.4f,0},{.12f,.08f,.82f},style.trim,0,.8f);
            }
            if (type == 'R' || type == '>' || type == '<') {
                bool on = std::find(signals.lit.begin(),signals.lit.end(),tile) != signals.lit.end();
                put(models.hex,pos+Vec{0,.22f,0},{.84f,.44f,.84f},ink);
                put(models.post,pos+Vec{0,.45f,0},{.68f,.05f,.68f},on ? style.signal : style.trim,0,.75f);
                if (type == 'R')
                    put(models.gem,pos+Vec{0,.72f,0},{.48f,.56f,.48f},on ? style.signal : ivory,time,.65f);
                else {
                    float side = type == '>' ? .22f : -.22f;
                    block(pos+Vec{side,.49f,0},{.52f,.31f,.32f},style.hot,0,1);
                }
            }
            if (type == 'G') {
                bool open = signals.open();
                unsigned tint = open ? style.signal : style.hot;
                block(pos+Vec{0,.02f,0},{.95f,.06f,.95f},tint,0,.5f);
                for (float side : {-.39f,.39f}) {
                    put(models.hex,pos+Vec{.2f,.41f,side},{.23f,.82f,.23f},style.wall);
                    put(models.gem,pos+Vec{.2f,.96f,side},{.23f,.31f,.23f},tint,0,.85f);
                }
                float lift = previous.open()+(int(open)-int(previous.open()))*progress;
                for (float offset : {-.21f,0.f,.21f})
                    block(pos+Vec{.2f,.42f-.86f*lift,offset},{.1f,.8f,.085f},tint,0,.6f);
            }
        }

    for (size_t index = 0; index < state.boxes.size(); ++index) {
        const auto& box = state.boxes[index];
        bool inRoom = level.inFold(box.pos);
        output = inRoom ? &room : &batch;
        Vec pos = inRoom ? location(box.pos) : mix(location(frame.previous.boxes[index].pos),location(box.pos),progress);
        pos = pos + Vec{(box.width()-1)*.5f,0,(box.height()-1)*.5f};
        bool longBox = box.width()+box.height() > 2;
        float angle = box.kind == 'v' ? pi/2 : 0;
        float length = longBox ? 1.75f : .75f;
        put(models.post,pos+Vec{.04f,.016f,.06f},{length*1.18f,.02f,.91f},ink,angle);
        unsigned wood = frame.view.paint ? 0x68bcb4 : 0xd57937;
        if (box.kind == '1' || box.kind == '2' || box.kind == '3') wood = pairColor(box.kind);
        if (box.kind == '*') wood = 0x23335e;
        block(pos+Vec{0,.36f,0},{length,.66f,.74f},ink,angle);
        block(pos+Vec{0,.37f,0},{length-.04f,.7f,.7f},wood,angle);
        for (float direction : {-1.f,1.f}) {
            Vec shift = {std::cos(angle),0,-std::sin(angle)};
            block(pos+shift*((length*.5f-.09f)*direction)+Vec{0,.38f,0},{.08f,.73f,.765f},style.trim,angle);
        }
        if (box.kind == '*') {
            put(models.hex,pos+Vec{0,.79f,0},{.68f,.12f,.68f},ink);
            put(models.gem,pos+Vec{0,1.08f,0},{.36f,.42f,.36f},style.hot,time,1);
            block(pos+Vec{0,.9f,0},{.82f,.08f,.12f},style.trim,0,.8f);
            block(pos+Vec{0,.9f,0},{.12f,.08f,.82f},style.trim,0,.8f);
        } else if (longBox) {
            block(pos+Vec{0,.745f,0},{1.08f,.042f,.1f},ink,angle);
            for (float direction : {-1.f,1.f})
                for (float side : {-1.f,1.f}) {
                    Vec arrow = {direction*.445f*std::cos(angle)+side*.093f*std::sin(angle),.748f,
                                 -direction*.445f*std::sin(angle)+side*.093f*std::cos(angle)};
                    block(pos+arrow,{.32f,.052f,.08f},ink,angle+direction*side*pi/4);
                }
        } else if (box.kind == 'B') {
            for (float direction : {-1.f,1.f})
                block(pos+Vec{0,.738f,0},{.68f,.046f,.092f},ink,direction*pi/4);
        } else if (box.kind == '1' || box.kind == '2' || box.kind == '3') {
            block(pos+Vec{0,.738f,0},{.62f,.046f,.62f},ink,pi/4);
            put(models.gem,pos+Vec{0,.91f,0},{.2f,.25f,.2f},pairColor(box.kind),0,.85f);
        } else {
            bool slash = box.kind == '/' || (box.kind == 'r' && box.turns%2 == 0);
            float diagonal = slash ? pi/4 : -pi/4;
            block(pos+Vec{0,.77f,0},{.73f,.1f,.73f},0x144461);
            block(pos+Vec{0,.86f,0},{.91f,.12f,.13f},style.trim,diagonal,1);
            if (box.kind == 'r')
                put(models.gem,pos+Vec{0,1.3f,0},{.44f,.52f,.44f},0xb45cff,time,1);
        }
    }
    output = &batch;
    for (Ray ray : signals.rays) {
        Vec from = location(ray.from), to = location(ray.to);
        float angle = ray.from.row == ray.to.row ? 0 : pi/2;
        Vec center = mix(from,to,.5f)+Vec{0,.49f,0};
        block(center,{1.02f,.11f,.11f},style.hot,angle,1);
        block(center+Vec{0,.056f,0},{1.02f,.025f,.031f},ivory,angle,1);
    }

    for (const Coin& coin : frame.game.coins) {
        if (coin.collected) continue;
        Cell tile = foldedCell(frame.game.level,coin.pos,state.fold);
        output = level.inFold(tile) ? &room : &batch;
        Vec pos = location(tile);
        float phase = time*4+coin.pos.col*.7+coin.pos.row*.3;
        float lift = .17f+.035f*std::sin(phase);
        float angle = time*2+coin.pos.col;
        put(models.post,pos+Vec{0,lift,0},{.36f,.07f,.36f},0xf6b73c,angle,.85);
        put(models.post,pos+Vec{0,lift+.045f,0},{.23f,.025f,.23f},0xffe7a0,angle,.9);
    }

    for (size_t guardIndex = 0; guardIndex < frame.game.level.guards.size(); ++guardIndex) {
        const Patrol& patrol = frame.game.level.guards[guardIndex];
        for (Cell baseTile : patrol.path) {
            Cell tile = foldedCell(frame.game.level,baseTile,state.fold);
            output = level.inFold(tile) ? &room : &batch;
            put(models.post,location(tile)+Vec{0,.014f,0},{.18f,.022f,.18f},0x89384d);
        }
        GuardPose pose = frame.game.guardPose(guardIndex);
        output = level.inFold(pose.from) ? &room : &batch;
        Vec guard = mix(location(pose.from),location(pose.to),pose.portion);
        Cell direction{pose.to.col-pose.from.col,pose.to.row-pose.from.row};
        float angle = std::atan2(float(direction.col),float(direction.row));
        float cosine = std::cos(angle), sine = std::sin(angle);
        auto local = [&](float x,float y,float z) {
            return guard+Vec{cosine*x+sine*z,y,-sine*x+cosine*z};
        };
        const unsigned armor = 0x12121b, plate = 0x302d3d, visor = 0xff5364;
        float stride = pose.waiting ? 0 : std::sin(time*9)*.11f;
        unsigned lamp = pose.waiting && int(time*6)%2 == 0 ? 0xffb34d : visor;
        put(models.post,guard+Vec{0,.022f,.04f},{.76f,.03f,.62f},armor,angle);
        for (float side : {-1.f,1.f})
            put(models.ball,local(side*.14f,.15f,side*stride),{.24f,.27f,.31f},armor,angle);
        put(models.hex,local(0,.4f,0),{.61f,.47f,.53f},plate,angle+pi/6);
        for (float side : {-1.f,1.f})
            block(local(side*.34f,.48f,0),{.19f,.19f,.42f},armor,angle);
        put(models.ball,local(0,.78f,0),{.67f,.61f,.62f},armor,angle);
        block(local(0,.81f,.29f),{.5f,.15f,.11f},lamp,angle,1);
        block(local(.37f,.38f,.03f),{.065f,.57f,.065f},visor,angle,.85f);
        put(models.gem,local(0,1.19f+.025f*std::sin(time*5),0),{.17f,.22f,.17f},lamp,time,1);
    }

    if (!room.empty()) {
        int quarter = (state.fold-frame.previous.fold+4)%4;
        if (quarter == 3) quarter = -1;
        float direction = float(quarter);
        float angle = -direction*pi/2*(1-progress);
        float cosine = std::cos(angle), sine = std::sin(angle);
        Vec pivot = location(frame.game.level.fold.pivot);
        auto turn = [&](Vec point) {
            return Vec{cosine*point.x+sine*point.z,point.y,-sine*point.x+cosine*point.z};
        };
        for (auto& vertex : room) {
            vertex.point = pivot+turn(vertex.point-pivot);
            vertex.normal = turn(vertex.normal);
        }
        batch.insert(batch.end(),room.begin(),room.end());
    }
    output = &batch;
    Vec player = mix(location(frame.previous.hero),location(state.hero),progress);
    bool hurtFlash = frame.game.invulnerable > 0 && int(time*12)%2 == 0;
    unsigned suit = hurtFlash ? style.hot : style.signal;
    if (frame.game.invulnerable > 0) player.x += .035f*std::sin(time*42);
    put(models.post,player+Vec{0,.02f,.05f},{.72f,.027f,.59f},ink);
    player.y += .095f*std::sin(progress*pi);
    for (float foot : {-.14f,.14f})
        put(models.ball,player+Vec{foot,.14f,.05f},{.24f,.24f,.29f},ink);
    put(models.hex,player+Vec{0,.34f,0},{.54f,.37f,.48f},suit,pi/6);
    put(models.ball,player+Vec{0,.69f,0},{.74f,.7f,.68f},hurtFlash ? style.hot : ivory);
    put(models.ball,player+Vec{-.065f,.78f,.225f},{.61f,.405f,.355f},ink);
    for (float eye : {-.105f,.105f})
        put(models.ball,player+Vec{eye-.084f,.852f,.365f},{.07f,.135f,.072f},suit,0,1);
    put(models.gem,player+Vec{0,1.23f+.04f*std::sin(time*3),0},{.23f,.28f,.23f},
        suit,time,.85f);
}
}
