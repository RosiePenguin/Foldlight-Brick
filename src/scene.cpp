#include "landscape.hpp"
#include <algorithm>

namespace fold {
int theme(int chapter) {
    constexpr int islands[] = {0,1,0,3,1,3,1,2,1,2,0,1,3,2,1,0,2,3,2,3};
    return chapter < int(std::size(islands)) ? islands[chapter] : chapter%4;
}

Palette palette(int chapter) {
    constexpr Palette themes[] = {
        {0x341934,0xe4aa77,0x663447,0xffcd52,0xff4831,0x4affe4},
        {0x060d30,0x5484af,0x263773,0x56edff,0xff357f,0x70ffac},
        {0x103b42,0xb9c780,0x38634d,0xffc243,0xff5432,0x44ffdf},
        {0x302459,0xd7accd,0x584e92,0xffcd67,0xff3160,0x4affdd}
    };
    return themes[theme(chapter)];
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
            auto corner = [&](Vec point, Vec local) {
                float horizontal = std::abs(face.x) > .9f ? local.z : local.x;
                float vertical = std::abs(face.y) > .9f ? local.z : local.y;
                output->push_back({point,face,tint,material,horizontal+.5f,vertical+.5f});
            };
            corner(first,triangle.first);
            corner(second,triangle.second);
            corner(third,triangle.third);
        }
    };
    auto block = [&](Vec pos, Vec size, unsigned color, float angle=0, float effect=0) {
        put(models.block,pos,size,color,angle,effect);
    };
    if (frame.view.studio) {
        const View& view = frame.view;
        put(models.hex,{0,-1.05f,0},{3.8f,.35f,3.8f},ink);
        put(models.hex,{0,-.84f,0},{3.62f,.10f,3.62f},style.trim,0,-3);
        block({0,-.61f,0},{2.48f,.39f,2.48f},view.paint ? 0x68bcb4 : 0xd57937,0,-2);
        put(models.post,{0,-.38f,0},{2.18f,.13f,2.18f},ink);
        put(models.hex,{0,-.29f,0},{1.98f,.05f,1.98f},style.signal,0,.65f);
        put(models.hex,{0,-.26f,0},{1.84f,.05f,1.84f},style.wall);
        for (int index = 0; index < 6; ++index) {
            float angle = index*pi/3;
            put(models.beacon,{.86f*std::cos(angle),-.19f,.86f*std::sin(angle)},
                {.09f,.18f,.09f},style.trim,angle,.8f);
        }
        put(models.gem,{0,view.gemLift+.7f*view.gemScale,0},
            Vec{1.3f,1.45f,1.3f}*view.gemScale,style.signal,view.gemYaw,-4);
        return;
    }
    int world = theme(frame.chapter);
    Landscape<decltype(put)> island{models,put,style,world,time};
    if (!frame.view.lab)
        island.landmarks(float(level.width()),float(level.height()),signals.open(),frame.handheld);
    const bool rotating = state.fold != frame.previous.fold;
    int foldTurn = (state.fold-frame.previous.fold+4)%4;
    if (foldTurn == 3) foldTurn = -1;
    const float foldAngle = foldTurn*pi/2*(1-progress);
    const float foldCosine = std::cos(foldAngle), foldSine = std::sin(foldAngle);
    auto turnWithRoom = [&](Vec point) {
        return Vec{foldCosine*point.x+foldSine*point.z,point.y,-foldSine*point.x+foldCosine*point.z};
    };
    const Vec foldPivot = location(frame.game.level.fold.pivot);
    if (level.fold.enabled) {
        put(models.post,foldPivot+Vec{0,-.84f,0},{.54f,1.62f,.54f},ink);
        put(models.hex,foldPivot+Vec{0,-.95f,0},{1.17f,.20f,1.17f},style.trim,0,-3);
        for (int tick = 0; tick < 16; ++tick) {
            float angle = tick*pi/8;
            Vec center = foldPivot+Vec{.43f*std::cos(angle),.03f,.43f*std::sin(angle)};
            float sweep = std::max(0.f,1.f-std::abs(tick-progress*15.f)*.55f);
            block(center,{.14f,.045f,.055f},rotating && sweep > .15f ? style.signal : style.trim,
                -angle+pi/2,rotating ? .32f+.65f*sweep : .3f);
        }
    }
    constexpr unsigned paving[] = {0xd39161,0x47759b,0x9bb871,0xc098bf};
    constexpr unsigned wallTops[] = {0x432a42,0x5464a5,0x75ac46,0x483367};
    constexpr unsigned stone[] = {0x794544,0x213261,0x664a3f,0x563566};
    for (int row = 0; row < level.height(); ++row)
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col,row};
            output = level.inFold(tile) ? &room : &batch;
            char type = level.at(tile);
            Vec pos = location(tile);
            if (level.fold.enabled && level.inFold(tile) && type != '~') {
                float drawOrder = .58f+.36f*float((row+col)%7)/6.f;
                bool docked = !rotating || progress >= drawOrder;
                unsigned rim = docked ? style.signal : style.trim;
                float edgeGlow = docked ? .9f : .34f;
                if (!level.inFold(tile+Cell{-1,0}))
                    block(pos+Vec{-.475f,.025f,0},{.055f,.05f,.94f},rim,0,edgeGlow);
                if (!level.inFold(tile+Cell{1,0}))
                    block(pos+Vec{.475f,.025f,0},{.055f,.05f,.94f},rim,0,edgeGlow);
                if (!level.inFold(tile+Cell{0,-1}))
                    block(pos+Vec{0,.025f,-.475f},{.94f,.05f,.055f},rim,0,edgeGlow);
                if (!level.inFold(tile+Cell{0,1}))
                    block(pos+Vec{0,.025f,.475f},{.94f,.05f,.055f},rim,0,edgeGlow);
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
            bool edge = row == 0 || col == 0 || row == level.height()-1 || col == level.width()-1;
            int pattern = (row*37+col*13+row*col*7)%11;
            block(pos+Vec{0,-.31f,0},{.998f,.49f,.998f},stone[world]);
            if (edge) {
                float depth = .52f+.086f*pattern;
                put(models.spire,pos+Vec{0,-.49f-depth*.5f,0},{1.18f,depth,1.18f},stone[world],pi/6,0,pi);
                block(pos+Vec{0,-.42f,0},{1.008f,.069f,1.008f},style.trim,0,.19f);
                if (world == 1 && col%2 == 0)
                    put(models.shard,pos+Vec{.18f,-.89f,.31f},{.37f,depth*1.54f,.37f},0x4aacff,0,-4,pi);
                if (world == 3 && row == level.height()-1 && col%4 == 1)
                    island.lantern(pos+Vec{0,-.77f,.53f},.82f);
            }
            if (type == '#') {
                float height = edge ? .16f+.014f*pattern : .61f;
                block(pos+Vec{0,height*.5f-.046f,0},{.984f,height+.08f,.984f},style.wall);
                Vec top = pos+Vec{0,height,0};
                if (world == 0 || world == 3) {
                    block(top,{.99f,.12f,.99f},world == 0 ? 0xb83b2d : 0xca4574);
                    put(models.roof,top+Vec{0,.16f,0},{1.43f,.26f,1.43f},wallTops[world],pi/4);
                    block(top+Vec{0,.238f,0},{.79f,.11f,.12f},style.trim,0,-3);
                    if (!edge || (row > 0 && row < level.height()-1 && row%3 == 1))
                        island.lantern(top+Vec{0,.46f,0},.56f);
                } else if (world == 1) {
                    put(models.hex,top,{1.1f,.17f,1.1f},wallTops[world],pi/6);
                    if (!edge || pattern%3 == 0)
                        island.coral(top,edge ? .48f : .78f,pattern%2 ? 0xff6981 : 0xce66ed);
                    else
                        put(models.shard,top+Vec{0,.145f,0},{.55f,.38f,.64f},0x478aea,pattern,-4);
                } else {
                    put(models.base,top,{1.39f,.24f,1.39f},wallTops[world],pi/4);
                    if (!edge) island.pine(top,.42f);
                    else {
                        put(models.crown,top+Vec{-.14f,.16f,0},{.72f,.45f,.83f},0x82be48,pattern);
                        if (pattern%2 == 0)
                            for (float side : {-1.f,1.f})
                                put(models.crown,top+Vec{side*.17f,.34f,.14f*side},{.17f,.13f,.17f},
                                    side < 0 ? 0xffdb39 : 0xfff6cb,0,.34f);
                    }
                }
                continue;
            }
            unsigned floorColor = pattern%3 ? style.floor : paving[world];
            block(pos+Vec{0,-.068f,0},{.982f,.136f,.982f},floorColor,0,-1);
            if (type == '.' && !level.inFold(tile)) {
                if (world == 0 && pattern%3 == 0)
                    for (float side : {-1.f,1.f})
                        put(models.beacon,pos+Vec{.24f*side,.014f,.26f},{.12f,.018f,.23f},
                            side < 0 ? 0xc94b27 : 0xf3af31,pattern*side);
                if (world == 1 || world == 3)
                    for (float side : {-1.f,1.f})
                        block(pos+Vec{.36f*side,.004f,.36f*side},{.081f,.01f,.081f},style.trim,pi/4,.21f);
                if (world == 2 && pattern%2)
                    for (int blade = 0; blade < 3; ++blade)
                        put(models.fin,pos+Vec{.22f+blade*.058f,.052f,-.28f},{.055f,.14f,.055f},
                            0x639246,0,0,(blade-1)*.45f);
            }
            if (type == 'M' || type == 'S') {
                const bool moon = type == 'M';
                const bool active = state.lightSealActive(tile,type);
                const unsigned mark = moon ? 0xe1d5ff : (active ? 0xffe265 : 0xf19635);
                const unsigned rim = active ? style.signal : (moon ? 0x9863d4 : 0xe56b32);
                const float glow = active ? .86f+.12f*std::sin(time*4) : .38f;
                // Keep the inlaid glyph legible even in the crate's shadow.
                put(models.post,pos+Vec{0,.025f,0},{.96f,.05f,.96f},rim,0,glow);
                put(models.post,pos+Vec{0,.058f,0},{.78f,.035f,.78f},ink,0,1);
                if (moon) {
                    put(models.post,pos+Vec{-.015f,.085f,0},{.55f,.025f,.55f},mark,0,1);
                    put(models.post,pos+Vec{.092f,.103f,-.066f},{.445f,.02f,.445f},ink,0,1);
                } else {
                    put(models.post,pos+Vec{0,.085f,0},{.32f,.03f,.32f},mark,0,1);
                    for (int ray = 0; ray < 8; ++ray) {
                        float angle = ray*pi/4;
                        Vec offset{.269f*std::cos(angle),.085f,.269f*std::sin(angle)};
                        block(pos+offset,{.13f,.03f,.062f},mark,-angle,1);
                    }
                }
                if (active) for (int i = 0; i < 4; ++i) {
                    float angle = time*1.4f+i*pi/2;
                    Vec offset{.43f*std::cos(angle),.105f,.43f*std::sin(angle)};
                    put(models.beacon,pos+offset,{.094f,.15f,.094f},style.signal,angle,2);
                }
            }
            if (type == 's' || type == 'p') {
                bool pressed = state.boxAt(tile) >= 0;
                bool wasPressed = frame.previous.boxAt(tile) >= 0;
                float depression = .036f*(float(wasPressed)+(float(pressed)-float(wasPressed))*progress);
                if (world == 0) {
                    put(models.hex,pos+Vec{0,.025f,0},{.89f,.07f,.89f},ink,pi/6);
                    put(models.post,pos+Vec{0,.066f-depression,0},{.81f,.09f,.81f},
                        pressed ? style.signal : 0xf79435,0,pressed ? .58f : 0.f);
                    for (int mark = 0; mark < 4; ++mark) {
                        float direction = mark*pi/2;
                        Vec edge{.37f*std::cos(direction),.021f,.37f*std::sin(direction)};
                        block(pos+edge,{.21f,.055f,.08f},pressed ? style.signal : style.trim,
                            -direction,pressed ? .97f : .32f);
                    }
                    block(pos+Vec{0,.122f-depression,0},{.32f,.036f,.32f},ink,pi/4);
                    put(models.beacon,pos+Vec{0,.157f-depression,0},{.19f,.051f,.19f},style.trim,0,.76f);
                } else {
                unsigned rim = pressed ? style.signal : style.trim;
                float angle = type == 's' ? pi/4 : 0;
                float scale = type == 's' ? .69f : .92f;
                block(pos+Vec{0,.02f,0},{scale,.045f,scale},rim,angle,.85f);
                block(pos+Vec{0,.049f,0},{scale*.72f,.025f,scale*.72f},ink,angle);
                put(type == 's' ? models.base : models.post,pos+Vec{0,.066f-depression*.45f,0},
                    {.32f,.04f,.32f},rim,0,.8f);
                }
                if (pressed && !wasPressed && !rotating && progress < 1.f) {
                    for (int marker = 0; marker < 8; ++marker) {
                        float angle = marker*pi/4;
                        float radial = .37f+progress*.31f;
                        Vec ripple{radial*std::cos(angle),.069f,radial*std::sin(angle)};
                        put(models.beacon,pos+ripple,{.14f,.09f,.14f},style.signal,angle,2);
                    }
                }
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
                bool on = (!rotating || progress >= .93f)
                    && std::find(signals.lit.begin(),signals.lit.end(),tile) != signals.lit.end();
                put(models.hex,pos+Vec{0,.22f,0},{.84f,.44f,.84f},ink);
                put(models.post,pos+Vec{0,.45f,0},{.68f,.05f,.68f},on ? style.signal : style.trim,0,.75f);
                if (type == 'R') {
                    float pulse = on ? .055f*std::sin(time*5) : 0;
                    put(models.gem,pos+Vec{0,.85f+pulse,0},{.62f,.74f,.62f},
                        on ? style.signal : ivory,time,on ? .48f : .06f);
                    if (world == 1) {
                        for (int segment = 0; segment < 12; ++segment) {
                            float arc = segment*pi/6+(on ? time*1.4f : 0.f);
                            Vec segmentCenter = pos+Vec{.44f*std::cos(arc),.85f+.28f*std::sin(arc),
                                                       .27f*std::sin(arc)};
                            put(models.block,segmentCenter,{.07f,.19f,.08f},
                                on ? style.signal : 0x526d9e,0,on ? .70f : .24f,arc);
                        }
                    }
                    if (on) for (int index = 0; index < 4; ++index) {
                        float angle = time*1.6f+index*pi/2;
                        put(models.beacon,pos+Vec{.4f*std::cos(angle),.73f,.4f*std::sin(angle)},
                            {.11f,.22f,.11f},style.signal,angle,.86f);
                    }
                } else {
                    Cell direction = level.emitterDirection(tile);
                    Vec along{float(direction.col),0,float(direction.row)};
                    float angle = direction.row ? pi/2 : 0;
                    block(pos+along*.22f+Vec{0,.49f,0},{.52f,.31f,.32f},style.hot,angle,1);
                }
            }
            if (type == 'G') {
                bool open = signals.open();
                unsigned tint = open ? style.signal : style.hot;
                block(pos+Vec{0,.02f,0},{.95f,.06f,.95f},tint,0,.5f);
                for (float side : {-.39f,.39f}) {
                    put(models.hex,pos+Vec{.2f,.41f,side},{.28f,.82f,.28f},style.wall);
                    for (float height : {.1f,.73f})
                        put(models.hex,pos+Vec{.2f,height,side},{.32f,.085f,.32f},style.trim,0,-3);
                    put(models.gem,pos+Vec{.2f,.96f,side},{.23f,.31f,.23f},tint,0,.85f);
                }
                block(pos+Vec{.2f,1.17f,0},{.23f,.11f,1.23f},ink);
                block(pos+Vec{.2f,1.22f,0},{.24f,.058f,1.29f},style.trim,0,-3);
                put(models.beacon,pos+Vec{.2f,1.34f,0},{.31f,.39f,.31f},tint,time,.87f);
                if (open) {
                    for (int spark = 0; spark < 7; ++spark) {
                        float phase = time*.65f+spark/7.f;
                        float cycle = phase-std::floor(phase);
                        Vec offset{.29f*std::cos(spark*3.f),.12f+cycle*1.32f,.31f*std::sin(spark*5.f)};
                        put(models.beacon,pos+offset,{.055f,.16f,.055f},style.signal,phase,2);
                    }
                }
                int visibleLocks = std::min(signals.total,7);
                for (int lock = 0; lock < visibleLocks; ++lock) {
                    float distance = (lock-(visibleLocks-1)*.5f)*.125f;
                    put(models.beacon,pos+Vec{.06f,1.10f,distance},{.08f,.11f,.085f},
                        lock < signals.active ? style.signal : 0xbd7444,0,.94f);
                }
                float phase = rotating ? std::clamp((progress-.86f)/.14f,0.f,1.f) : progress;
                float lift = previous.open()+(int(open)-int(previous.open()))*phase;
                for (float offset : {-.21f,0.f,.21f})
                    block(pos+Vec{.2f,.42f-.86f*lift,offset},{.1f,.8f,.085f},tint,0,.6f);
            }
        }

    for (size_t index = 0; index < state.boxes.size(); ++index) {
        const auto& box = state.boxes[index];
        bool inRoom = level.inFold(box.pos);
        output = inRoom ? &room : &batch;
        Vec pos = inRoom && rotating ? location(box.pos)
            : mix(location(frame.previous.boxes[index].pos),location(box.pos),progress);
        if (frame.overlay.blocked && state.boxAt(*frame.overlay.blocked) == int(index)) {
            float shake = .055f*std::sin(frame.overlay.bump*95.f);
            pos = pos+Vec{shake,0,shake*.35f};
        }
        pos = pos + Vec{(box.width()-1)*.5f,0,(box.height()-1)*.5f};
        bool longBox = box.width()+box.height() > 2;
        float angle = box.kind == 'v' ? pi/2 : 0;
        float length = longBox ? 1.75f : .75f;
        put(models.post,pos+Vec{.04f,.016f,.06f},{length*1.18f,.02f,.91f},ink,angle);
        constexpr unsigned cargo[] = {0xdd6532,0x9864d9,0xd57d37,0xbf4764};
        unsigned wood = frame.view.paint ? 0x68bcb4 : cargo[world];
        if (box.kind == '1' || box.kind == '2' || box.kind == '3') wood = pairColor(box.kind);
        if (box.kind == '*') wood = 0x23335e;
        block(pos+Vec{0,.36f,0},{length,.66f,.74f},wood,angle,-2);
        for (float height : {.112f,.63f})
            block(pos+Vec{0,height,0},{length+.016f,.078f,.78f},ink,angle);
        block(pos+Vec{0,.37f,0},{length-.04f,.7f,.7f},wood,angle,-2);
        for (float direction : {-1.f,1.f}) {
            Vec shift = {std::cos(angle),0,-std::sin(angle)};
            block(pos+shift*((length*.5f-.09f)*direction)+Vec{0,.38f,0},{.08f,.73f,.765f},style.trim,angle,-3);
        }
        if (box.kind == '*') {
            put(models.hex,pos+Vec{0,.79f,0},{.68f,.12f,.68f},ink);
            put(models.gem,pos+Vec{0,1.08f,0},{.36f,.42f,.36f},style.hot,time,1);
            block(pos+Vec{0,.9f,0},{.82f,.08f,.12f},style.trim,0,.8f);
            block(pos+Vec{0,.9f,0},{.12f,.08f,.82f},style.trim,0,.8f);
        } else if (longBox) {
            if (world == 2) {
                Vec forward{std::cos(angle),0,-std::sin(angle)};
                Vec across{std::sin(angle),0,std::cos(angle)};
                for (float axle : {-.56f,.56f}) {
                    for (float side : {-1.f,1.f}) {
                        Vec wheel = pos+forward*axle+across*(side*.34f)+Vec{0,.19f,0};
                        put(models.hex,wheel,{.32f,.125f,.32f},ink,angle,0,pi*.5f);
                        put(models.hex,wheel+across*(side*.04f),{.18f,.14f,.18f},style.trim,angle,-3,pi*.5f);
                    }
                }
            }
            block(pos+Vec{0,.745f,0},{1.08f,.042f,.1f},ink,angle);
            for (float direction : {-1.f,1.f})
                for (float side : {-1.f,1.f}) {
                    Vec arrow = {direction*.445f*std::cos(angle)+side*.093f*std::sin(angle),.748f,
                                 -direction*.445f*std::sin(angle)+side*.093f*std::cos(angle)};
                    block(pos+arrow,{.32f,.052f,.08f},ink,angle+direction*side*pi/4);
                }
        } else if (box.kind == 'B' && world == 0) {
            block(pos+Vec{0,.74f,0},{.82f,.095f,.80f},0xb64222);
            block(pos+Vec{0,.80f,0},{.73f,.06f,.68f},0x67304a);
            put(models.beacon,pos+Vec{0,.851f,0},{.34f,.14f,.34f},style.trim,0,.66f);
            for (float side : {-1.f,1.f}) {
                block(pos+Vec{side*.28f,.54f,.384f},{.088f,.22f,.05f},style.trim,0,-3);
                block(pos+Vec{side*.28f,.54f,-.384f},{.088f,.22f,.05f},style.trim,0,-3);
            }
        } else if (box.kind == 'B') {
            for (float direction : {-1.f,1.f})
                block(pos+Vec{0,.738f,0},{.79f,.05f,.092f},ink,direction*pi/4);
            put(models.hex,pos+Vec{0,.789f,0},{.30f,.068f,.30f},style.trim,0,-3);
            put(models.beacon,pos+Vec{0,.835f,0},{.17f,.10f,.17f},ivory,0,.48f);
        } else if (box.kind == '1' || box.kind == '2' || box.kind == '3') {
            block(pos+Vec{0,.738f,0},{.62f,.046f,.62f},ink,pi/4);
            const Mesh& mark = box.kind == '1' ? models.post : (box.kind == '2' ? models.base : models.hex);
            put(mark,pos+Vec{0,.79f,0},{.42f,.08f,.42f},pairColor(box.kind),0,.85f);
        } else {
            bool slash = box.kind == '/' || (box.kind == 'r' && box.turns%2 == 0);
            float diagonal = slash ? pi/4 : -pi/4;
            if (box.kind == 'r' && !rotating && box.turns != frame.previous.boxes[index].turns) {
                int turn = (box.turns-frame.previous.boxes[index].turns+4)%4;
                diagonal += (turn == 1 ? 1.f : -1.f)*(1-progress)*pi/2;
            }
            block(pos+Vec{0,.77f,0},{.73f,.1f,.73f},0x144461,0,-3);
            block(pos+Vec{0,.86f,0},{.94f,.094f,.28f},0x454979,diagonal,-3);
            block(pos+Vec{0,.92f,0},{.90f,.11f,.111f},world == 1 ? 0xa2faff : style.trim,diagonal,.78f);
            for (float end : {-.405f,.405f})
                put(models.beacon,pos+Vec{end*std::cos(diagonal),.94f,-end*std::sin(diagonal)},
                    {.13f,.105f,.185f},style.signal,diagonal,.74f);
            if (box.kind == 'r')
                put(models.gem,pos+Vec{0,1.3f,0},{.44f,.52f,.44f},0xb45cff,time,1);
        }
    }
    output = &batch;
    if (frame.chapter == 0 && !frame.view.lab && frame.overlay.screen == Screen::play
        && !signals.open()) {
        for (const auto& box : state.boxes) {
            if (box.kind != 'B') continue;
            for (int col = box.pos.col+1; col < level.width(); ++col) {
                Cell tile{col,box.pos.row};
                if (level.at(tile) == '#') break;
                if (level.at(tile) != 'p' || state.boxAt(tile) >= 0) continue;
                Vec start = location(box.pos), end = location(tile);
                for (int spark = 0; spark < 3; ++spark) {
                    float phase = time*.68f+spark/3.f;
                    float portion = .15f+.7f*(phase-std::floor(phase));
                    Vec center = mix(start,end,portion)+Vec{0,.072f,0};
                    put(models.beacon,center,{.15f,.08f,.105f},style.trim,0,2);
                }
                break;
            }
        }
    }
    const bool lightConnected = !rotating || progress >= .93f;
    if (lightConnected) for (Ray ray : signals.rays) {
        Vec from = location(ray.from), to = location(ray.to);
        float angle = ray.from.row == ray.to.row ? 0 : pi/2;
        Vec center = mix(from,to,.5f)+Vec{0,.49f,0};
        block(center,{1.02f,.11f,.11f},style.hot,angle,2);
        block(center+Vec{0,.056f,0},{1.02f,.025f,.031f},ivory,angle,2);
        if (frame.overlay.inspect) {
            Vec direction = to-from;
            float arrow = std::atan2(direction.x,direction.z);
            put(models.fin,from+direction*.59f+Vec{0,.76f,0},
                {.21f,.34f,.18f},style.signal,arrow-pi/2,2,-pi/2);
        }
    }

    for (const Coin& coin : frame.game.coins) {
        if (coin.collected) continue;
        Cell tile = foldedCell(frame.game.level,coin.pos,state.fold);
        output = level.inFold(tile) ? &room : &batch;
        Vec pos = location(tile);
        float phase = time*4+coin.pos.col*.7+coin.pos.row*.3;
        float lift = .17f+.035f*std::sin(phase);
        float angle = time*2+coin.pos.col;
        put(models.post,pos+Vec{0,lift,0},{.36f,.07f,.36f},0xf6b73c,angle,.85f);
        put(models.post,pos+Vec{0,lift+.045f,0},{.23f,.025f,.23f},0xffe7a0,angle,.9f);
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
        if (!rotating && guardIndex < frame.replayPreviousGuards.size()) {
            const GuardPose& earlier = frame.replayPreviousGuards[guardIndex];
            Vec oldGuard = mix(location(earlier.from),location(earlier.to),earlier.portion);
            guard = mix(oldGuard,guard,progress);
        }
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
        for (auto& vertex : room) {
            vertex.point = foldPivot+turnWithRoom(vertex.point-foldPivot);
            vertex.normal = turnWithRoom(vertex.normal);
        }
        batch.insert(batch.end(),room.begin(),room.end());
    }
    output = &batch;
    if (frame.overlay.inspect && level.fold.enabled) {
        put(models.post,foldPivot+Vec{0,1.16f,0},{.075f,2.32f,.075f},0xffcc4c,0,2);
        put(models.cone,foldPivot+Vec{0,2.44f,0},{.22f,.29f,.22f},0xffcc4c,0,2);
        for (int mark = 0; mark < 16; ++mark) {
            float angle = mark*pi/8;
            put(models.beacon,foldPivot+Vec{.81f*std::cos(angle),.1f,.81f*std::sin(angle)},
                {.08f,.12f,.08f},style.signal,angle,2);
        }
    }
    if (frame.overlay.blocked && frame.overlay.bump > 0.f && !frame.view.lab) {
        Vec tile = location(*frame.overlay.blocked);
        unsigned tint = 0xff7c4d;
        for (float side : {-1.f,1.f}) block(tile+Vec{0,.089f,0},{.66f,.031f,.049f},tint,side*pi/4,2);
    }
    Vec player = mix(location(frame.previous.hero),location(state.hero),progress);
    bool hurtFlash = frame.game.invulnerable > 0.f && int(time*12)%2 == 0;
    if (frame.game.invulnerable > 0.f) player.x += .035f*std::sin(time*42);
    unsigned shell = hurtFlash ? style.hot : ivory;
    const bool walking = !(frame.previous.hero == state.hero);
    float stride = walking ? std::sin(progress*pi) : 0.f;
    float startYaw = std::atan2(float(frame.previous.facing.col),float(frame.previous.facing.row));
    float endYaw = std::atan2(float(state.facing.col),float(state.facing.row));
    float yaw = startYaw+std::remainder(endYaw-startYaw,2*pi)*progress;
    float cosine = std::cos(yaw), sine = std::sin(yaw);
    auto actor = [&](const Mesh& mesh, Vec center, Vec size, unsigned tint,
                     float angle = 0.f, float material = 0.f, float tilt = 0.f) {
        Vec offset = center-player;
        Vec turned{cosine*offset.x+sine*offset.z,offset.y,-sine*offset.x+cosine*offset.z};
        put(mesh,player+turned,size,tint,angle+yaw,material,tilt);
    };
    float idle = std::sin(time*3.2f);
    float hop = frame.game.won() && !frame.game.gameOver() ? .20f*std::abs(std::sin(time*5)) : .11f*stride;
    actor(models.post,player+Vec{0,.024f,.055f},{.84f,.03f,.72f},ink);
    player.y += hop;
    constexpr unsigned scarves[] = {0xe5292a,0xff6477,0xff7227,0x05a7a7};
    unsigned scarf = hurtFlash ? style.hot : scarves[world];
    for (float side : {-1.f,1.f}) {
        actor(models.ball,player+Vec{side*.15f,.14f,.05f+side*.13f*stride},{.26f,.24f,.33f},ink);
        actor(models.crown,player+Vec{side*.32f,.36f+hop,.05f-side*.1f*stride},
            {.22f,.28f,.22f},ivory,0,0,-side*(.22f+hop*3));
    }
    actor(models.spire,player+Vec{0,.36f,0},{.63f,.43f,.58f},hurtFlash ? style.hot : 0x174663,pi/6);
    actor(models.post,player+Vec{0,.5f,0},{.71f,.16f,.67f},scarf,0,.16f);
    for (int strip = 0; strip < 3; ++strip) {
        float wave = std::sin(time*4-strip*.64f);
        actor(models.block,player+Vec{.30f+strip*.134f,.48f+.051f*wave,-.15f-strip*.085f},
            {.22f,.074f,.15f},strip == 2 ? style.trim : scarf,.55f,.21f,.23f*wave);
    }

    Vec head = player+Vec{0,.83f+idle*.024f,.025f};
    actor(models.ball,head,{.91f,.79f,.82f},shell);
    for (float side : {-1.f,1.f}) {
        float tilt = -side*(.34f+.065f*idle);
        Vec ear = head+Vec{side*.294f,.284f,-.032f};
        actor(models.cone,ear,{.315f,.50f,.34f},shell,0,0,tilt);
        actor(models.cone,ear+Vec{0,.045f,.073f},{.19f,.29f,.22f},0xff835c,0,.25f,tilt);
        actor(models.spire,ear+Vec{side*.071f,.185f,0},{.12f,.147f,.128f},ink,0,0,tilt);
    }
    actor(models.ball,head+Vec{-.071f,.094f,.252f},{.775f,.539f,.452f},0x201935);
    float blink = std::sin(time*2.15f) > .988f ? .041f : .194f;
    for (float side : {-1.f,1.f}) {
        actor(models.ball,head+Vec{side*.144f-.092f,.18f,.434f},{.092f,blink,.116f},0x76fff8,0,1);
        actor(models.crown,head+Vec{side*.24f-.079f,.082f,.403f},{.094f,.047f,.077f},0xff8d79,0,.73f);
    }
    const View& view = frame.view;
    actor(models.gem,head+Vec{0,.61f+view.gemLift+.045f*idle,0},
        Vec{.27f,.34f,.27f}*view.gemScale,style.signal,(view.lab ? 0.f : time)+view.gemYaw,-4);
}
}
