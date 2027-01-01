#include "mesh.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fold {
Mesh cube() {
    Vec vertices[8];
    for (int index = 0; index < 8; ++index)
        vertices[index] = {float(index&1)-.5f, float((index>>1)&1)-.5f, float(index>>2)-.5f};
    const int faces[][4] = {{0,2,3,1},{4,5,7,6},{0,4,6,2},{1,3,7,5},{2,6,7,3},{0,1,5,4}};
    Mesh shape;
    for (auto& face : faces) {
        shape.push_back({vertices[face[0]],vertices[face[1]],vertices[face[2]]});
        shape.push_back({vertices[face[0]],vertices[face[2]],vertices[face[3]]});
    }
    return shape;
}

static Vec ring(int index, int sides, float radius, float height) {
    float angle = 2*pi*index/sides;
    return {radius*std::cos(angle), height, radius*std::sin(angle)};
}

Mesh lathe(int sides, float bottom, float top) {
    Mesh shape;
    for (int index = 0; index < sides; ++index) {
        Vec low = ring(index,sides,bottom,-.5f), high = ring(index,sides,top,.5f);
        Vec nextLow = ring(index+1,sides,bottom,-.5f), nextHigh = ring(index+1,sides,top,.5f);
        if (bottom > 0) {
            shape.push_back({{0,-.5f,0},low,nextLow});
            shape.push_back({low,high,nextLow});
        }
        if (top > 0) {
            shape.push_back({{0,.5f,0},nextHigh,high});
            shape.push_back({high,nextHigh,nextLow});
        }
    }
    return shape;
}

Mesh sphere(int slices, int rings) {
    Mesh shape;
    auto point = [&](int slice, int band) {
        float angle = pi*(float(band)/rings - .5f);
        return ring(slice,slices,.5f*std::cos(angle),.5f*std::sin(angle));
    };
    for (int band = 0; band < rings; ++band)
        for (int slice = 0; slice < slices; ++slice) {
            Vec low = point(slice,band), high = point(slice,band+1);
            Vec nextLow = point(slice+1,band), nextHigh = point(slice+1,band+1);
            if (band) shape.push_back({low,high,nextLow});
            if (band+1 < rings) shape.push_back({high,nextHigh,nextLow});
        }
    return shape;
}

Mesh crystal(int sides) {
    if (sides < 3 || sides > 64) throw std::invalid_argument("Invalid crystal sides");
    Mesh shape;
    for (int index = 0; index < sides; ++index) {
        Vec waist = ring(index,sides,.5f,-.08f);
        Vec nextWaist = ring(index+1,sides,.5f,-.08f);
        Vec crown = ring(2*index+1,2*sides,.36f,.24f);
        Vec nextCrown = ring(2*index+3,2*sides,.36f,.24f);
        shape.push_back({{0,-.5f,0},waist,nextWaist});
        shape.push_back({waist,crown,nextWaist});
        shape.push_back({crown,nextCrown,nextWaist});
        shape.push_back({{0,.5f,0},nextCrown,crown});
    }
    return shape;
}

Mesh readObj(const std::string& path) {
    std::ifstream file(path);
    std::vector<Vec> points;
    Mesh mesh;
    for (std::string line; std::getline(file,line);) {
        std::istringstream input(line);
        std::string tag;
        input >> tag;
        if (tag == "v") {
            Vec point{};
            if (!(input >> point.x >> point.y >> point.z)) throw std::runtime_error("Bad vertex");
            points.push_back(point);
        } else if (tag == "f") {
            std::vector<Vec> face;
            for (std::string token; input >> token && token[0] != '#';) {
                int index = std::stoi(token.substr(0,token.find('/')));
                face.push_back(points.at(index > 0 ? index-1 : int(points.size())+index));
            }
            if (face.size() < 3) throw std::runtime_error("Bad face");
            for (size_t index = 2; index < face.size(); ++index)
                mesh.push_back({face[0],face[index-1],face[index]});
        }
    }
    if (mesh.empty()) throw std::runtime_error("No geometry in " + path);
    return mesh;
}

void writeObj(const Mesh& mesh, const std::string& path) {
    std::ofstream file(path);
    int index = 1;
    for (const auto& triangle : mesh) {
        for (Vec point : {triangle.first,triangle.second,triangle.third})
            file << "v " << point.x << ' ' << point.y << ' ' << point.z << '\n';
        file << "f " << index << ' ' << index+1 << ' ' << index+2 << '\n';
        index += 3;
    }
    file.close();
    if (!file) throw std::runtime_error("Could not export " + path);
}
}
