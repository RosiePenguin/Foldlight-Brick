#include "render.hpp"
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#include <SDL.h>
#include <SDL_opengles2.h>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <stdexcept>

namespace fold {
#define FOLD_GL(FOR_GL) \
    FOR_GL(GetString) \
    FOR_GL(Viewport) \
    FOR_GL(Clear) \
    FOR_GL(ClearColor) \
    FOR_GL(Enable) \
    FOR_GL(Disable) \
    FOR_GL(CreateShader) \
    FOR_GL(ShaderSource) \
    FOR_GL(CompileShader) \
    FOR_GL(GetShaderiv) \
    FOR_GL(GetShaderInfoLog) \
    FOR_GL(CreateProgram) \
    FOR_GL(AttachShader) \
    FOR_GL(BindAttribLocation) \
    FOR_GL(LinkProgram) \
    FOR_GL(GetProgramiv) \
    FOR_GL(GetProgramInfoLog) \
    FOR_GL(UseProgram) \
    FOR_GL(GenBuffers) \
    FOR_GL(BindBuffer) \
    FOR_GL(BufferData) \
    FOR_GL(EnableVertexAttribArray) \
    FOR_GL(VertexAttribPointer) \
    FOR_GL(DrawArrays) \
    FOR_GL(GetUniformLocation) \
    FOR_GL(Uniform3f) \
    FOR_GL(Uniform1f) \
    FOR_GL(DeleteProgram) \
    FOR_GL(DeleteShader) \
    FOR_GL(DeleteBuffers) \
    FOR_GL(ReadPixels) \
    FOR_GL(TexImage2D) \
    FOR_GL(TexParameteri) \
    FOR_GL(GenTextures) \
    FOR_GL(BindTexture) \
    FOR_GL(DeleteTextures) \
    FOR_GL(GetError)
#define DECLARE_GL(name) static decltype(&gl##name) name;
FOLD_GL(DECLARE_GL)
#undef DECLARE_GL

static GLuint program, buffer, texture;
static Batch batch;
static const char* vertexShader = R"(
attribute vec3 point;
attribute vec3 normal;
attribute vec3 color;
attribute float effect;
uniform vec3 rightAxis, upAxis, depthAxis, camera, lamp;
uniform float power, toon, overlay;
varying vec3 shade, world;
varying float material;
void main() {
    world = point;
    material = effect;
    if (overlay > 0.5) {
        gl_Position = vec4(point,1.0);
        shade = color;
    } else {
        vec3 delta = lamp - point;
        float diffuse = max(dot(normal, normalize(delta)),0.0);
        float sun = max(dot(normal,normalize(vec3(-0.35,0.82,0.45))),0.0);
        float bounce = 0.42 + 0.45*sun + power*diffuse*9.0/(8.0+dot(delta,delta));
        if (toon > 0.5) bounce = floor(bounce*3.0+0.35)/3.0;
        shade = color * mix(bounce, 1.2, clamp(effect,0.0,1.0));
        gl_Position = vec4(dot(point,rightAxis)+camera.x, dot(point,upAxis)+camera.y,
                           -dot(point,depthAxis)*0.045,1.0);
    }
}
)";
static const char* fragmentShader = R"(
#ifdef GL_ES
precision mediump float;
#endif
varying vec3 shade, world;
varying float material;
uniform sampler2D pattern;
uniform float tiles;
void main() {
    vec3 rgb = shade;
    if (material < -0.5 && tiles > 0.5) {
        rgb *= texture2D(pattern,world.xz*tiles).rgb;
    }
    gl_FragColor = vec4(rgb,1.0);
}
)";

static GLuint compile(GLenum type, const char* code, bool es) {
    GLuint shader = CreateShader(type);
    const char* sources[] = {es ? "#version 100\n" : "#version 120\n",code};
    ShaderSource(shader,2,sources,nullptr);
    CompileShader(shader);
    GLint ok = 0;
    GetShaderiv(shader,GL_COMPILE_STATUS,&ok);
    if (!ok) {
        char log[2048]{};
        GetShaderInfoLog(shader,sizeof(log),nullptr,log);
        throw std::runtime_error(log);
    }
    return shader;
}

void initRenderer(bool es) {
#define BIND_GL(name) name = reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress("gl" #name)); \
    if (!name) throw std::runtime_error("Missing gl" #name);
    FOLD_GL(BIND_GL)
#undef BIND_GL
    std::cout << "GL " << GetString(GL_VERSION) << " / " << GetString(GL_RENDERER) << std::endl;
    program = CreateProgram();
    GLuint vert = compile(GL_VERTEX_SHADER,vertexShader,es);
    GLuint frag = compile(GL_FRAGMENT_SHADER,fragmentShader,es);
    AttachShader(program,vert);
    AttachShader(program,frag);
    BindAttribLocation(program,0,"point");
    BindAttribLocation(program,1,"normal");
    BindAttribLocation(program,2,"color");
    BindAttribLocation(program,3,"effect");
    LinkProgram(program);
    GLint ok = 0;
    GetProgramiv(program,GL_LINK_STATUS,&ok);
    if (!ok) {
        char log[2048]{};
        GetProgramInfoLog(program,sizeof(log),nullptr,log);
        throw std::runtime_error(log);
    }
    DeleteShader(vert);
    DeleteShader(frag);
    UseProgram(program);
    GenBuffers(1,&buffer);
    BindBuffer(GL_ARRAY_BUFFER,buffer);
    for (GLuint index = 0; index < 4; ++index) {
        EnableVertexAttribArray(index);
        VertexAttribPointer(index,index == 3 ? 1 : 3,GL_FLOAT,GL_FALSE,sizeof(Vertex),
                            reinterpret_cast<void*>(size_t(index)*sizeof(Vec)));
    }
    GenTextures(1,&texture);
    BindTexture(GL_TEXTURE_2D,texture);
    unsigned char surface[16*16*4];
    for (int row = 0; row < 16; ++row)
        for (int col = 0; col < 16; ++col) {
            int index = (row*16+col)*4;
            unsigned char grey = (row == 1 || col == 1) ? 214 : 249 + ((row*7+col*13)%7);
            surface[index] = surface[index+1] = surface[index+2] = grey;
            surface[index+3] = 255;
        }
    TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,16,16,0,GL_RGBA,GL_UNSIGNED_BYTE,surface);
    TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    batch.reserve(48000);
}

static void scalar(const char* name, float value) {
    Uniform1f(GetUniformLocation(program,name),value);
}
static void vector(const char* name, Vec value) {
    Uniform3f(GetUniformLocation(program,name),value.x,value.y,value.z);
}
static void flush(bool overlay) {
    if (overlay) Disable(GL_DEPTH_TEST);
    else Enable(GL_DEPTH_TEST);
    scalar("overlay",overlay ? 1.f : 0.f);
    BufferData(GL_ARRAY_BUFFER,batch.size()*sizeof(Vertex),batch.data(),GL_STREAM_DRAW);
    DrawArrays(GL_TRIANGLES,0,GLsizei(batch.size()));
    batch.clear();
}

void draw(const Geometry& models, const Frame& frame) {
    const View& view = frame.view;
    auto sky = palette(frame.chapter).sky;
    Viewport(0,0,frame.width,frame.height);
    ClearColor((sky>>16)/255.f,((sky>>8)&255)/255.f,(sky&255)/255.f,1);
    Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    float aspect = float(frame.width)/frame.height;
    float cosine = std::cos(view.yaw), sine = std::sin(view.yaw);
    float tilt = std::sin(view.pitch), rise = std::cos(view.pitch);
    float wide = frame.game.level.width()*std::abs(cosine)+frame.game.level.height()*std::abs(sine);
    float deep = frame.game.level.width()*std::abs(sine)+frame.game.level.height()*std::abs(cosine);
    float scale = view.zoom*std::min(1.86f*aspect/(wide+.45f),1.54f/(deep*tilt+1.5f*rise));
    vector("rightAxis",Vec{cosine,0,-sine}*(scale/aspect));
    vector("upAxis",Vec{-sine*tilt,rise,-cosine*tilt}*scale);
    vector("depthAxis",{sine*rise,tilt,cosine*rise});
    vector("camera",{view.panX,view.panY-.035f,0});
    vector("lamp",{view.lightX,3.0f,1.5f});
    scalar("power",view.strength*(1+.055f*std::sin(5*frame.time)));
    scalar("toon",frame.chapter%4 == 2);
    scalar("tiles",float(view.texture));
    buildScene(batch,models,frame);
    flush(false);
    buildHud(batch,frame);
    flush(true);
}

void capture(const std::string& path, int width, int height) {
    std::vector<unsigned char> pixels(width*height*4);
    ReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
    if (GetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL capture error");
    for (int row = 0; row < height/2; ++row)
        std::swap_ranges(pixels.begin()+row*width*4,pixels.begin()+(row+1)*width*4,
                         pixels.begin()+(height-row-1)*width*4);
    SDL_Surface* surface = SDL_CreateRGBSurfaceFrom(pixels.data(),width,height,32,width*4,
                                                    0xff,0xff00,0xff0000,0xff000000);
    if (!surface) throw std::runtime_error(SDL_GetError());
    int status = SDL_SaveBMP(surface,path.c_str());
    SDL_FreeSurface(surface);
    if (status) throw std::runtime_error(SDL_GetError());
}
void closeRenderer() {
    DeleteTextures(1,&texture);
    DeleteBuffers(1,&buffer);
    DeleteProgram(program);
}
}
