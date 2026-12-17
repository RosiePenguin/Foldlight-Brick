#pragma once
#include "game.hpp"
#include "mesh.hpp"
#include <string>

namespace fold {
struct View {
    float yaw = -.31f, pitch = 1.01f, zoom = 1, panX = 0, panY = 0;
    float lightX = -2.8f, strength = 1.0f;
    int texture = 1, paint = 0;
    bool lab = false;
};
struct Frame {
    const Game& game;
    const State& previous;
    View view;
    int chapter, count, width, height;
    float time, progress;
    bool handheld;
    std::string notice;
};
struct Vertex { Vec point, normal, color; float effect; };
using Batch = std::vector<Vertex>;
struct Geometry {
    Mesh block = cube(), ball = sphere(10,7), post = lathe(14,.5f,.5f),
         cone = lathe(8,.5f,0), hex = lathe(6,.5f,.5f), base = lathe(4,.5f,.36f),
         gem = readObj("assets/beacon.obj");
};
struct Palette { unsigned sky, floor, wall, trim, hot, signal; };
Palette palette(int chapter);
void buildScene(Batch& batch, const Geometry& models, const Frame& frame);
void buildHud(Batch& batch, const Frame& frame);
void initRenderer(bool es);
void draw(const Geometry& models, const Frame& frame);
void capture(const std::string& path, int width, int height);
void closeRenderer();
}
