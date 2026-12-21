#pragma once
#include "render.hpp"

namespace fold {

template<class Draw>
struct Landscape {
    const Geometry& mesh;
    const Draw& put;
    Palette colors;
    int world;
    float time;

    void lantern(Vec center, float size) const {
        put(mesh.crown,center,Vec{.46f,.60f,.46f}*size,0xff533b,0,.72f);
        put(mesh.post,center,Vec{.45f,.19f,.45f}*size,0xffcb66,0,.87f);
        for (float sign : {-1.f,1.f})
            put(mesh.hex,center+Vec{0,.29f*sign*size,0},Vec{.30f,.08f,.30f}*size,0x542844);
        put(mesh.spire,center+Vec{0,-.43f*size,0},Vec{.09f,.22f,.09f}*size,0xffaf36);
    }

    void maple(Vec root, float size, float phase) const {
        float sway = .055f*std::sin(time*1.5f+phase);
        put(mesh.spire,root+Vec{0,.65f*size,0},Vec{.49f,1.52f,.49f}*size,0x53273b,phase,0,.13f);
        for (float side : {-1.f,1.f}) {
            put(mesh.hex,root+Vec{side*.32f,1.07f,0}*size,Vec{.17f,.99f,.17f}*size,
                0x713441,0,0,-side*.91f);
            put(mesh.crown,root+Vec{.65f*side+sway,1.43f+.13f*side,0}*size,
                Vec{1.48f,.89f,1.33f}*size,side > 0 ? 0xff6b27 : 0xe82c35,phase,.16f);
        }
        put(mesh.crown,root+Vec{sway,1.93f,-.13f}*size,Vec{1.88f,1.07f,1.54f}*size,
            0xffab30,phase+sway,.19f);
        put(mesh.crown,root+Vec{-.12f,1.51f,.45f}*size,Vec{1.13f,.68f,1.09f}*size,0xca2036);
    }

    void shrine(Vec root) const {
        for (float side : {-1.f,1.f}) {
            Vec pillar = root+Vec{side*.91f,0,0};
            put(mesh.post,pillar+Vec{0,1,0},{.24f,2.12f,.24f},0xf33825,0,.19f);
            put(mesh.hex,pillar+Vec{0,.31f,0},{.34f,.63f,.34f},0x312238);
            put(mesh.post,pillar+Vec{0,.65f,0},{.31f,.07f,.31f},0xffb743,0,-3);
            lantern(pillar+Vec{side*.35f,1.11f,0},.80f);
            put(mesh.block,root+Vec{side*1.55f,2.09f,0},{.64f,.16f,.47f},0x30223d,0,0,side*.26f);
        }
        put(mesh.block,root+Vec{0,1.46f,0},{2.92f,.15f,.18f},0xe63223,0,.2f);
        put(mesh.block,root+Vec{0,1.87f,0},{3.1f,.18f,.3f},0xff5024);
        put(mesh.block,root+Vec{0,2.02f,0},{2.6f,.16f,.47f},0x30223d);
        put(mesh.block,root+Vec{0,1.65f,.16f},{.47f,.63f,.1f},0x412139);
        put(mesh.beacon,root+Vec{0,1.68f,.24f},{.27f,.45f,.13f},0xffdc68,0,.84f);
    }

    void jellyfish(Vec center, float size, float phase) const {
        float cycle = time*2+phase;
        center.y += .21f*std::sin(cycle);
        float bell = 1.25f+.11f*std::cos(cycle);
        put(mesh.crown,center,Vec{bell,.77f,bell}*size,0xbb64ff,phase,.38f);
        put(mesh.post,center+Vec{0,-.16f,0}*size,Vec{bell,.13f,bell}*size,0x72faff,phase,.82f);
        put(mesh.crown,center+Vec{-.09f,.21f,.06f}*size,Vec{.7f,.44f,.69f}*size,0xffa4ed,0,.5f);
        for (int arm = 0; arm < 5; ++arm) {
            float angle = arm*2*pi/5;
            Vec joint = center+Vec{.37f*std::cos(angle),-.2f,.37f*std::sin(angle)}*size;
            for (int link = 0; link < 3; ++link) {
                float turn = .56f*std::sin(cycle+angle+link);
                Vec delta = Vec{std::sin(turn),-std::cos(turn),0}*(size*.31f);
                put(mesh.hex,joint+delta*.5f,Vec{.057f,.35f,.057f}*size,
                    arm%2 ? 0x4de6f1 : 0xe68cff,0,.64f,turn);
                joint = joint+delta;
            }
        }
    }

    void coral(Vec root, float size, unsigned tint) const {
        put(mesh.hex,root+Vec{0,.4f*size,0},Vec{.14f,.92f,.14f}*size,tint,0,.3f);
        for (float side : {-1.f,1.f}) {
            float lift = .35f+.12f*side;
            put(mesh.hex,root+Vec{side*.17f,lift,0}*size,Vec{.12f,.5f,.12f}*size,
                tint,0,.28f,-side*.81f);
            put(mesh.spire,root+Vec{side*.34f,lift+.39f,0}*size,Vec{.17f,.5f,.17f}*size,
                tint,0,.41f);
        }
    }

    void orrery(Vec center, bool active) const {
        unsigned tint = active ? colors.signal : colors.trim;
        put(mesh.shard,center,{.97f,1.55f,.97f},tint,time,-4);
        for (int ring = 0; ring < 2; ++ring) {
            float radius = ring ? 1.19f : .88f;
            float heading = ring ? -.42f : .29f;
            for (int step = 0; step < 24; ++step) {
                float angle = step*pi/12+time*(ring ? .26f : -.47f);
                float across = radius*std::cos(angle);
                Vec pos = center+Vec{across*std::cos(heading),radius*std::sin(angle),-across*std::sin(heading)};
                put(mesh.block,pos,{.065f,radius*.266f,.087f},ring ? 0xe9b457 : 0x78edf8,
                    heading,ring ? .14f : .62f,angle);
                if (step%6 == 0) put(mesh.beacon,pos,{.25f,.37f,.25f},tint,heading,.8f,angle);
            }
        }
    }

    void pine(Vec root, float size) const {
        put(mesh.hex,root+Vec{0,.34f*size,0},Vec{.26f,.7f,.26f}*size,0x703d33);
        constexpr unsigned layers[] = {0x136762,0x278451,0x77bc4e};
        for (int layer = 0; layer < 3; ++layer) {
            float width = 1.32f-.26f*layer;
            put(mesh.cone,root+Vec{0,.8f+.39f*layer,0}*size,Vec{width,1.12f,width}*size,
                layers[layer],layer*.47f,.09f);
        }
    }

    void mill(Vec root, bool active) const {
        put(mesh.spire,root+Vec{0,.99f,0},{1.6f,2.2f,1.6f},0xffdea2);
        put(mesh.cone,root+Vec{0,2.29f,0},{1.57f,1.03f,1.57f},0xe74b29);
        put(mesh.hex,root+Vec{0,1.76f,0},{1.25f,.15f,1.25f},0x783d2c);
        Vec axle = root+Vec{0,1.58f,.72f};
        for (int blade = 0; blade < 4; ++blade) {
            float angle = blade*pi/2+time*.54f;
            Vec radial{std::cos(angle),std::sin(angle),0};
            put(mesh.block,axle+radial*.75f,{1.5f,.093f,.10f},0x693f33,0,0,angle);
            put(mesh.block,axle+radial*1.03f+Vec{0,0,.066f},{.93f,.34f,.05f},0xfff0bc,0,.17f,angle);
            put(mesh.block,axle+radial*1.37f+Vec{0,0,.102f},{.11f,.35f,.04f},0xef5432,0,0,angle);
        }
        put(mesh.crown,axle+Vec{0,0,.11f},{.41f,.41f,.32f},active ? colors.signal : 0xf28d22,0,.42f);
    }

    void pagoda(Vec root, int tiers) const {
        for (int floor = 0; floor < tiers; ++floor) {
            Vec center = root+Vec{0,.66f*floor,0};
            float span = 1.52f-.2f*floor;
            put(mesh.block,center+Vec{0,.23f,0},{span*.62f,.51f,span*.62f},0xaa3456);
            for (float side : {-1.f,1.f})
                put(mesh.block,center+Vec{side*span*.16f,.22f,span*.32f},{.15f,.27f,.05f},0xffce68,0,.95f);
            put(mesh.block,center+Vec{0,.45f,0},{span,.08f,span},0xffb34e,0,.24f);
            put(mesh.roof,center+Vec{0,.66f,0},{span*1.53f,.38f,span*1.53f},0x34306b,pi/4);
        }
        put(mesh.shard,root+Vec{0,.66f*tiers+.36f,0},{.25f,.54f,.25f},0xffde88,0,.8f);
    }

    void cloud(Vec center, float size) const {
        put(mesh.crown,center,Vec{2.8f,.77f,1.29f}*size,0xcabcec,0,.27f);
        for (float side : {-1.f,1.f})
            put(mesh.crown,center+Vec{side*.54f,.27f+side*.12f,0}*size,
                Vec{1.42f,.96f,1.13f}*size,0xffe3dc,side,.34f);
    }

    void landmarks(float width, float depth, bool active, bool handheld) const {
        float edge = width*.5f;
        float back = .5f-depth*.5f;
        Vec rear{-.6f,.24f,back-.28f};
        if (world == 0) shrine(rear);
        if (world == 1) orrery(rear+Vec{0,1.15f,0},active);
        if (world == 2) mill(rear+Vec{-.8f,-.1f,-.3f},active);
        if (world == 3) pagoda(rear,3);
        for (float side : {-1.f,1.f}) {
            Vec root{side*(edge-.43f),.2f,back+.23f};
            Vec satellite{side*(edge+1.08f),-.85f,side*.97f};
            put(mesh.spire,satellite+Vec{0,-.59f,0},{1.61f,1.23f,1.61f},colors.wall,0,0,pi);
            put(mesh.hex,satellite,{1.72f,.17f,1.72f},colors.floor);
            if (world == 0) {
                maple(root,side < 0 ? 1.21f : .89f,side);
                maple(satellite,.67f,side+.73f);
                lantern(root+Vec{-.54f*side,.79f,.44f},.77f);
            } else if (world == 1) {
                for (int rock = 0; rock < 3; ++rock)
                    put(mesh.shard,root+Vec{side*.4f*(rock-1),.69f,.15f*rock},
                        {.62f,rock == 1 ? 2.73f : 1.83f,.65f},rock == 1 ? 0x8653ef : 0x44d6fd,
                        rock*.86f,-4,.34f*(rock-1));
                jellyfish(satellite+Vec{0,2.05f,0},side < 0 ? 1.16f : .8f,side);
                coral(satellite,.91f,0xff5378);
            } else if (world == 2) {
                pine(root,1.22f);
                pine(root+Vec{-.85f*side,0,.07f},.78f);
                pine(satellite,.92f);
            } else {
                pagoda(root,side < 0 ? 2 : 1);
                cloud(satellite,1.19f);
                lantern(satellite+Vec{0,1.75f+.24f*std::sin(time+side),0},1.32f);
            }
        }
        for (int index = 0; index < (handheld ? 14 : 28); ++index) {
            float side = index%2 ? 1.f : -1.f;
            float cycle = time*(.12f+.01f*(index%5))+index*.618f;
            float phase = cycle-std::floor(cycle);
            float across = edge+.56f+.85f*std::sin(index*4.9f+time*.39f);
            Vec center{side*across,phase*4.3f-1.65f,std::sin(index*3.72f)*depth*.57f};
            if (world == 0) {
                center.y = .77f-center.y;
                put(mesh.beacon,center,{.13f,.041f,.23f},index%3 ? 0xff9628 : 0xf64323,time+index,.34f,cycle*6);
            } else if (world == 1) {
                float size = .048f+.031f*(index%4);
                put(mesh.crown,center,{size,size,size},0x95f9ff,cycle,.56f);
            } else if (world == 2) {
                put(mesh.beacon,center,{.075f,.15f,.075f},0xffee66,cycle,.95f);
            } else if (index%3 == 0) lantern(center,.49f);
            else put(mesh.beacon,center,{.04f,.14f,.04f},0xffda81,cycle,.88f);
        }
    }
};
}
