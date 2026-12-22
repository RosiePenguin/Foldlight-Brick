#pragma once
#include "game.hpp"
#include "mesh.hpp"
#include "session.hpp"
#include <string>

namespace fold {
struct View {
    float yaw = -.26f, pitch = .86f, zoom = 1, panX = 0, panY = 0;
    float lightX = -2.8f, strength = 1.0f;
    int texture = 1, paint = 0, material = 0;
    bool normalViz = false, shadows = true, bloom = true;
    int lightColor = 0;
    bool studio = false, wire = false;
    float gemScale = 1, gemLift = 0, gemYaw = 0;
    int facets = 6;
    bool lab = false;
};
struct Frame {
    const Game& game;
    const State& previous;
    View view;
    int chapter, count, width, height;
    float time, progress, frameMs;
    bool handheld;
    std::string notice;
    const Overlay& overlay;
    size_t steps;
    const std::vector<GuardPose>& replayPreviousGuards;
};
struct Vertex { Vec point, normal, color; float effect; float u = 0, v = 0; };
using Batch = std::vector<Vertex>;
struct Geometry {
    Mesh block = cube(), ball = sphere(10,7), post = lathe(14,.5f,.5f),
         cone = lathe(8,.5f,0), hex = lathe(6,.5f,.5f), base = lathe(4,.5f,.36f),
         beacon = readObj("assets/beacon.obj"), gem = crystal(6),
         crown = sphere(7,4), spire = lathe(6,.5f,.2f), roof = lathe(4,.5f,.09f),
         shard = crystal(5), fin = lathe(3,.5f,0);
};
struct Palette { unsigned sky, floor, wall, trim, hot, signal; };
Palette palette(int chapter);
int theme(int chapter);
bool shadowAvailable();
void finishFrame();
void buildScene(Batch& batch, const Geometry& models, const Frame& frame);
void buildHud(Batch& batch, const Frame& frame);
void initRenderer(bool es);
void draw(const Geometry& models, const Frame& frame);
void capture(const std::string& path, int width, int height);
void closeRenderer();
}
