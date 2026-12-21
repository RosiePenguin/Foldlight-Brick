#include "mesh.hpp"
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace fold;
int main(int argc, char** argv) {
    Mesh shapes[] = {cube(), sphere(10,7), lathe(14,.5f,.5f), lathe(8,.5f,0),
                     lathe(6,.5f,.5f), lathe(4,.5f,.36f), readObj(argc > 1 ? argv[1] : "assets/beacon.obj"),
                     crystal(5),crystal(8)};
    size_t expected[] = {12,120,56,16,24,16,8,20,32};
    for (size_t index = 0; index < std::size(shapes); ++index) {
        auto& shape = shapes[index];
        if (shape.size() != expected[index]) throw std::runtime_error("Incorrect triangle count");
        for (const auto& face : shape) {
            Vec axis = normal(face.second-face.first,face.third-face.first);
            Vec center = face.first+face.second+face.third;
            if (axis.x*center.x+axis.y*center.y+axis.z*center.z <= 0)
                throw std::runtime_error("Inward face");
        }
        writeObj(shape,"roundtrip.obj");
        auto restored = readObj("roundtrip.obj");
        if (restored.size() != shape.size()) throw std::runtime_error("Lost faces");
        auto close = [](Vec original, Vec loaded) {
            Vec delta = original-loaded;
            return std::abs(delta.x)+std::abs(delta.y)+std::abs(delta.z) < .00001f;
        };
        for (size_t face = 0; face < shape.size(); ++face)
            if (!close(shape[face].first,restored[face].first) ||
                !close(shape[face].second,restored[face].second) ||
                !close(shape[face].third,restored[face].third))
                throw std::runtime_error("OBJ coordinates changed");
    }
    std::cout << "Primitives, beacon and crystals passed winding and OBJ checks\n";
}
