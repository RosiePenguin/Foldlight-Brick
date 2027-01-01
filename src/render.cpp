#include "render.hpp"
#include "shaders.hpp"
#define SDL_USE_BUILTIN_OPENGL_DEFINITIONS
#include <SDL.h>
#include <SDL_opengles2.h>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <stdexcept>

namespace fold {
#define FOLD_GL(FOR_GL) \
    FOR_GL(ActiveTexture) \
    FOR_GL(Uniform1i) \
    FOR_GL(Finish) \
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

#define TARGET_GL(FOR_GL) \
    FOR_GL(GenFramebuffers) \
    FOR_GL(BindFramebuffer) \
    FOR_GL(CheckFramebufferStatus) \
    FOR_GL(FramebufferTexture2D) \
    FOR_GL(DeleteFramebuffers) \
    FOR_GL(GenRenderbuffers) \
    FOR_GL(BindRenderbuffer) \
    FOR_GL(RenderbufferStorage) \
    FOR_GL(FramebufferRenderbuffer) \
    FOR_GL(DeleteRenderbuffers)
#define DECLARE_TARGET(name) static decltype(&gl##name) name;
TARGET_GL(DECLARE_TARGET)
#undef DECLARE_TARGET

struct Target {
    GLuint framebuffer = 0, image = 0, depth = 0;
    int width = 0, height = 0;
    void release() {
        if (depth) DeleteRenderbuffers(1,&depth);
        if (framebuffer) DeleteFramebuffers(1,&framebuffer);
        if (image) DeleteTextures(1,&image);
        *this = {};
    }
    bool resize(int wide, int tall, bool depthTest, bool nearest = false) {
        if (width == wide && height == tall) return framebuffer != 0;
        release();
        width = wide;
        height = tall;
        GenTextures(1,&image);
        BindTexture(GL_TEXTURE_2D,image);
        TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,nearest ? GL_NEAREST : GL_LINEAR);
        TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,nearest ? GL_NEAREST : GL_LINEAR);
        TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
        GenFramebuffers(1,&framebuffer);
        BindFramebuffer(GL_FRAMEBUFFER,framebuffer);
        FramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,image,0);
        if (depthTest) {
            GenRenderbuffers(1,&depth);
            BindRenderbuffer(GL_RENDERBUFFER,depth);
            RenderbufferStorage(GL_RENDERBUFFER,GL_DEPTH_COMPONENT16,width,height);
            FramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,depth);
        }
        bool valid = CheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        BindFramebuffer(GL_FRAMEBUFFER,0);
        if (!valid || GetError() != GL_NO_ERROR) {
            std::cerr << "Offscreen target unavailable " << wide << "x" << tall << '\n';
            release();
            width = wide;
            height = tall;
            return false;
        }
        return true;
    }
};

static Target shadow, scene, blurX, blurY;
static bool targets;
static GLuint program, worldProgram, shadowProgram, screenProgram, buffer, screenBuffer, texture;
static Batch batch;
bool shadowAvailable() { return shadow.framebuffer != 0; }
void finishFrame() { Finish(); }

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

static GLuint link(const char* vertexShader, const char* fragmentShader, bool es) {
    program = CreateProgram();
    GLuint vert = compile(GL_VERTEX_SHADER,vertexShader,es);
    GLuint frag = compile(GL_FRAGMENT_SHADER,fragmentShader,es);
    AttachShader(program,vert);
    AttachShader(program,frag);
    BindAttribLocation(program,0,"point");
    BindAttribLocation(program,1,"normal");
    BindAttribLocation(program,2,"color");
    BindAttribLocation(program,3,"effect");
    BindAttribLocation(program,4,"uv");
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
    return program;
}

static void use(GLuint selected) {
    program = selected;
    UseProgram(program);
}
static void scalar(const char* name, float value) {
    Uniform1f(GetUniformLocation(program,name),value);
}
static void vector(const char* name, Vec value) {
    Uniform3f(GetUniformLocation(program,name),value.x,value.y,value.z);
}
static void samplers(GLuint first, GLuint second) {
    ActiveTexture(GL_TEXTURE1);
    BindTexture(GL_TEXTURE_2D,second);
    ActiveTexture(GL_TEXTURE0);
    BindTexture(GL_TEXTURE_2D,first);
}
static void vertices(GLuint selected) {
    BindBuffer(GL_ARRAY_BUFFER,selected);
    const size_t offsets[] = {offsetof(Vertex,point),offsetof(Vertex,normal),offsetof(Vertex,color),
                              offsetof(Vertex,effect),offsetof(Vertex,u)};
    const int sizes[] = {3,3,3,1,2};
    for (GLuint index = 0; index < 5; ++index) {
        EnableVertexAttribArray(index);
        VertexAttribPointer(index,sizes[index],GL_FLOAT,GL_FALSE,sizeof(Vertex),
                            reinterpret_cast<void*>(offsets[index]));
    }
}
void initRenderer(bool es) {
#define BIND_GL(name) name = reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress("gl" #name)); \
    if (!name) throw std::runtime_error("Missing gl" #name);
    FOLD_GL(BIND_GL)
#undef BIND_GL
    std::cout << "GL " << GetString(GL_VERSION) << " / " << GetString(GL_RENDERER) << std::endl;
    targets = true;
#define LOAD_TARGET(name) name = reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress("gl" #name)); \
    if (!name) name = reinterpret_cast<decltype(name)>(SDL_GL_GetProcAddress("gl" #name "EXT")); \
    targets = targets && name != nullptr;
    TARGET_GL(LOAD_TARGET)
#undef LOAD_TARGET
    worldProgram = link(worldVertex,worldFragment,es);
    screenProgram = link(screenVertex,screenFragment,es);
    shadowProgram = link(shadowVertex,shadowFragment,es);
    use(worldProgram);
    Uniform1i(GetUniformLocation(program,"shadowMap"),1);
    use(screenProgram);
    Uniform1i(GetUniformLocation(program,"halo"),1);
    Disable(GL_DITHER);
    int resolution = es ? 512 : 1024;
    if (targets) shadow.resize(resolution,resolution,true,true);
    std::cout << "Shadow map " << (shadowAvailable() ? resolution : 0) << std::endl;
    GenBuffers(1,&buffer);
    GenBuffers(1,&screenBuffer);
    BindBuffer(GL_ARRAY_BUFFER,screenBuffer);
    Vertex screen[] = {{{-1,-1,0},{},{},0},{{3,-1,0},{},{},0},{{-1,3,0},{},{},0}};
    BufferData(GL_ARRAY_BUFFER,sizeof(screen),screen,GL_STATIC_DRAW);

    GenTextures(1,&texture);
    BindTexture(GL_TEXTURE_2D,texture);
    constexpr int side = 64;
    unsigned char surface[side*side*4];
    for (int row = 0; row < side; ++row)
        for (int col = 0; col < side; ++col) {
            int index = (row*side+col)*4;
            int grain = ((row*73+col*31+row*col*23)%13);
            int rim = std::min({row,col,side-1-row,side-1-col});
            bool corner = std::abs(row-31)+std::abs(col-31) > 53;
            surface[index] = rim < 2 ? 166 : (rim == 3 || corner ? 255 : 224+grain);
            float wave = .69f*row+.95f*std::sin(.19f*col+.17f*row);
            surface[index+1] = row%16 == 0 ? 126 : int(210+grain+30*std::sin(wave));
            surface[index+2] = surface[index+3] = 255;
        }
    TexImage2D(GL_TEXTURE_2D,0,GL_RGBA,side,side,0,GL_RGBA,GL_UNSIGNED_BYTE,surface);
    TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    batch.reserve(48000);
}

static void destination(const Target& target) {
    if (targets) BindFramebuffer(GL_FRAMEBUFFER,target.framebuffer);
    Viewport(0,0,target.width,target.height);
}
static void screenPass(const Target& target, int pass, GLuint source, GLuint halo, Vec stride) {
    destination(target);
    samplers(source,halo);
    scalar("pass",float(pass));
    vector("strideUV",stride);
    DrawArrays(GL_TRIANGLES,0,3);
}

void draw(const Geometry& models, const Frame& frame) {
    const View& view = frame.view;
    const auto& level = frame.game.level;
    // Unit vertical component for both shadow passes. Shrine crates are
    // roughly 0.8 tiles high, so their tops project one tile to the east.
    const Vec sun = level.hasLightSeals && !view.studio
        ? Vec{-1.25f,1,0} : Vec{-.68f,1,.51f};
    const float extent = float(std::max(level.width(),level.height())+4);
    Target display{0,0,0,frame.width,frame.height};
    int wide = std::max(1,frame.width/4), tall = std::max(1,frame.height/4);
    int factor = !frame.handheld && frame.width <= 1280 && frame.height <= 960 ? 2 : 1;
    bool composite = targets && (view.bloom || factor > 1)
                     && scene.resize(frame.width*factor,frame.height*factor,true);
    bool glow = view.bloom && !view.normalViz && !view.wire && composite
                && blurX.resize(wide,tall,false) && blurY.resize(wide,tall,false);
    bool shade = view.shadows && !view.normalViz && !view.wire && shadowAvailable();
    batch.clear();
    buildScene(batch,models,frame);
    if (view.wire) {
        size_t count = batch.size();
        batch.resize(count*2);
        for (size_t end = count; end > 0; end -= 3) {
            Vertex first = batch[end-3], second = batch[end-2], third = batch[end-1];
            size_t index = (end-3)*2;
            for (Vertex corner : {first,second,second,third,third,first}) batch[index++] = corner;
        }
    }
    vertices(buffer);
    BufferData(GL_ARRAY_BUFFER,batch.size()*sizeof(Vertex),batch.data(),GL_STREAM_DRAW);
    if (shade) {
        destination(shadow);
        Enable(GL_DEPTH_TEST);
        ClearColor(1,1,1,1);
        Clear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        use(shadowProgram);
        vector("sunVector",sun);
        scalar("extent",extent);
        DrawArrays(GL_TRIANGLES,0,GLsizei(batch.size()));
    }
    auto rgb = [](unsigned color) -> Vec {
        return {(color>>16)/255.f,((color>>8)&255)/255.f,(color&255)/255.f};
    };
    Palette style = palette(frame.chapter);
    Disable(GL_DEPTH_TEST);
    vertices(screenBuffer);
    use(screenProgram);
    vector("sky",rgb(style.sky));
    vector("accent",rgb(style.trim));
    scalar("clockTime",frame.time);
    scalar("biome",view.studio ? -1.f : float(theme(frame.chapter)));
    scalar("ratio",float(frame.width)/frame.height);
    screenPass(composite ? scene : display,0,texture,texture,{});
    Clear(GL_DEPTH_BUFFER_BIT);

    Enable(GL_DEPTH_TEST);
    vertices(buffer);
    use(worldProgram);
    samplers(texture,shade ? shadow.image : texture);
    vector("sunVector",sun);
    scalar("overlay",0);
    scalar("extent",extent);
    scalar("shadowStep",shade ? 1.f/shadow.width : 0);
    float aspect = float(frame.width)/frame.height;
    float cosine = std::cos(view.yaw), sine = std::sin(view.yaw);
    float tilt = std::sin(view.pitch), rise = std::cos(view.pitch);
    float span = frame.game.level.width()*std::abs(cosine)+frame.game.level.height()*std::abs(sine);
    float deep = frame.game.level.width()*std::abs(sine)+frame.game.level.height()*std::abs(cosine);
    float scale = view.zoom*std::min(1.89f*aspect/(span+2.35f),1.52f/(deep*tilt+2.15f*rise));
    if (view.studio) scale = view.zoom*std::min(.44f*aspect,.38f);
    vector("rightAxis",Vec{cosine,0,-sine}*(scale/aspect));
    vector("upAxis",Vec{-sine*tilt,rise,-cosine*tilt}*scale);
    vector("depthAxis",{sine*rise,tilt,cosine*rise});
    vector("camera",{view.panX,view.panY-(view.studio ? .035f : .075f),0});
    vector("lamp",{view.lightX,3.0f,1.5f});
    scalar("power",view.strength*(1+.055f*std::sin(5*frame.time)));
    constexpr Vec colors[] = {{1,.86f,.67f},{.49f,.85f,1},{1,.45f,.56f}};
    constexpr Vec finishes[] = {{9,.065f,1},{31,.58f,.22f},{88,1.38f,0}};
    vector("finish",finishes[view.material]);
    vector("lightColor",colors[view.lightColor]);
    scalar("normalViz",view.normalViz);
    scalar("toon",theme(frame.chapter) == 2);
    scalar("tiles",float(view.texture));
    DrawArrays(view.wire ? GL_LINES : GL_TRIANGLES,0,GLsizei(batch.size()));
    Disable(GL_DEPTH_TEST);
    if (composite) {
        vertices(screenBuffer);
        use(screenProgram);
        if (glow) {
            screenPass(blurX,1,scene.image,texture,{.5f/wide,.5f/tall,0});
            screenPass(blurY,2,blurX.image,texture,{1.f/wide,0,0});
            screenPass(blurX,2,blurY.image,texture,{0,1.f/tall,0});
        }
        screenPass(display,3,scene.image,glow ? blurX.image : texture,{0,0,glow ? .59f : 0.f});
    }
    batch.clear();
    buildHud(batch,frame);
    vertices(buffer);
    use(worldProgram);
    scalar("overlay",1);
    BufferData(GL_ARRAY_BUFFER,batch.size()*sizeof(Vertex),batch.data(),GL_STREAM_DRAW);
    DrawArrays(GL_TRIANGLES,0,GLsizei(batch.size()));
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
    shadow.release();
    scene.release();
    blurX.release();
    blurY.release();
    DeleteTextures(1,&texture);
    DeleteBuffers(1,&buffer);
    DeleteBuffers(1,&screenBuffer);
    DeleteProgram(worldProgram);
    DeleteProgram(screenProgram);
    DeleteProgram(shadowProgram);
}
}
