#pragma once

namespace fold {
constexpr const char* worldVertex = R"(
#ifdef GL_ES
precision mediump float;
#endif
attribute vec3 point, normal, color;
attribute float effect;
attribute vec2 uv;
uniform vec3 rightAxis, upAxis, depthAxis, camera;
uniform float overlay;
varying vec3 surface, world, face;
varying vec2 texCoord;
varying float kind;
void main() {
    world = point;
    surface = color;
    face = normal;
    kind = effect;
    texCoord = uv;
    gl_Position = vec4(dot(point,rightAxis)+camera.x, dot(point,upAxis)+camera.y,
                       -dot(point,depthAxis)*0.045,1.0);
    if (overlay > 0.5) gl_Position = vec4(point,1.0);
}
)";

constexpr const char* worldFragment = R"(
#ifdef GL_ES
precision mediump float;
#endif
varying vec3 surface, world, face;
varying vec2 texCoord;
varying float kind;
uniform sampler2D pattern, shadowMap;
uniform vec3 lamp, depthAxis, finish, lightColor, sunVector;
uniform float power, toon, overlay, normalViz, tiles, shadowStep, extent;
float visible(vec2 coord, float depth) {
    vec2 packedDepth = texture2D(shadowMap,coord).rg;
    return step(depth,packedDepth.x+packedDepth.y/255.0);
}
float sunlight(vec3 pos) {
    if (shadowStep <= 0.0) return 1.0;
    vec2 coord = (pos.xz - sunVector.xz*pos.y)/extent+.5;
    float depth = .5-pos.y*.2-.004;
    vec2 delta = vec2(.55,.55)*shadowStep;
    return .25*(visible(coord+delta,depth)+visible(coord-delta,depth)
               +visible(coord+vec2(delta.x,-delta.y),depth)
               +visible(coord+vec2(-delta.x,delta.y),depth));
}
void main() {
    if (overlay > .5) { gl_FragColor = vec4(surface,1.0); return; }
    vec3 axis = normalize(face);
    if (normalViz > .5) { gl_FragColor = vec4(axis*.5+.5,0.0); return; }
    vec3 base = surface;
    float gloss = 18.0;
    float specular = .065;
    if (kind < -3.5) {
        vec3 reflected = reflect(-depthAxis,axis);
        float fresnel = pow(1.0-clamp(dot(axis,depthAxis),0.0,1.0),3.0);
        float stripe = smoothstep(.88,.99,abs(dot(reflected,normalize(vec3(.45,.88,-.22)))));
        base *= .65+.55*abs(reflected.y);
        base += vec3(.43,.68,.81)*(fresnel+.6*stripe);
        gloss = 42.0;
        specular = 1.5;
    } else if (kind < -2.5) {
        gloss = 56.0;
        specular = .65;
    } else if (kind < -1.5) {
        gloss = finish.x;
        specular = finish.y;
        if (gloss > 60.0) base = mix(base,vec3(.53,.65,.78),.72);
        else if (gloss > 20.0) base = mix(base,vec3(.15,.66,.55),.62);
        if (tiles > .5) base *= mix(1.0,texture2D(pattern,texCoord*tiles).g,finish.z);
    } else if (kind < -.5 && tiles > .5) {
        base *= texture2D(pattern,texCoord*tiles).r;
    }
    vec3 delta = lamp-world;
    vec3 light = normalize(delta);
    vec3 halfway = normalize(light+depthAxis);
    float diffuse = max(dot(axis,light),0.0);
    float strength = power*11.0/(7.0+dot(delta,delta));
    float highlight = specular*pow(max(dot(axis,halfway),0.0),gloss)*step(.001,diffuse);
    float sun = max(dot(axis,normalize(sunVector)),0.0);
    float direct = sun*sunlight(world+axis*.022);
    vec3 energy = vec3(.31,.33,.41)+vec3(.63,.60,.56)*direct+lightColor*strength*diffuse;
    if (toon > .5) energy = floor(energy*4.0+.45)*.25;
    vec3 lit = base*energy + lightColor*highlight*strength;
    float edge = 1.0-clamp(dot(axis,depthAxis),0.0,1.0);
    lit += vec3(.08,.13,.20)*edge*edge;
    float glow = kind < -3.5 ? .13 : clamp(kind,0.0,1.0);
    vec3 rgb = mix(lit,base*1.08,glow);
    gl_FragColor = vec4(rgb,glow);
}
)";

constexpr const char* shadowVertex = R"(
attribute vec3 point;
attribute float effect;
uniform float extent;
uniform vec3 sunVector;
void main() {
    vec2 plane = point.xz - sunVector.xz*point.y;
    gl_Position = vec4(2.0*plane/extent,-.4*point.y,1.0);
    if (effect > 1.5) gl_Position.z = 2.0;
}
)";
constexpr const char* shadowFragment = R"(
#ifdef GL_ES
precision mediump float;
#endif
void main() {
    float depth = gl_FragCoord.z*255.0;
    gl_FragColor = vec4(floor(depth)/255.0,fract(depth),0.0,1.0);
}
)";

constexpr const char* screenVertex = R"(
#ifdef GL_ES
precision mediump float;
#endif
attribute vec3 point;
varying vec2 coord;
void main() {
    coord = point.xy*.5+.5;
    gl_Position = vec4(point.xy,0.0,1.0);
}
)";
constexpr const char* screenFragment = R"(
#ifdef GL_ES
precision mediump float;
#endif
varying vec2 coord;
uniform sampler2D source, halo;
uniform vec3 sky, accent, strideUV;
uniform float pass, clockTime, biome, ratio;

float ridge(float horizontal, float phase) {
    float broad = abs(fract(horizontal*3.0+phase)-.5);
    float middle = abs(fract(horizontal*7.0-phase)-.5);
    float detail = abs(fract(horizontal*16.0+phase)-.5);
    return broad*.34+middle*.14+detail*.045;
}

float disc(vec2 delta, float radius) {
    return 1.0-smoothstep(radius-.0015,radius+.0015,length(delta));
}

vec3 panorama() {
    vec2 point = vec2((coord.x-.5)*ratio,coord.y);
    float drift = clockTime*.009;
    float height = point.y;
    vec3 horizon = vec3(1.0,.54,.32);
    vec3 high = vec3(.40,.16,.34);
    vec3 distant = vec3(.62,.25,.29);
    vec3 nearHill = vec3(.29,.105,.20);
    if (biome > 1.5 && biome < 2.5) {
        horizon = vec3(.99,.88,.61);
        high = vec3(.19,.67,.80);
        distant = vec3(.31,.66,.58);
        nearHill = vec3(.09,.37,.34);
    } else if (biome > 2.5) {
        horizon = vec3(1.,.58,.57);
        high = vec3(.21,.18,.52);
        distant = vec3(.54,.39,.69);
        nearHill = vec3(.31,.24,.54);
    }
    vec3 background = mix(horizon,high,smoothstep(.5,1.08,height));
    if (biome > .5 && biome < 1.5) {
        background = mix(sky,vec3(.025,.58,.68),height*height);
        float current = point.x+.35*height;
        float wave = sin(current*24.0+drift*19.)+.55*sin(current*53.-drift*26.);
        background += vec3(.14,.46,.43)*max(wave,0.0)*height*height*.32;
        distant = vec3(.055,.21,.35);
        nearHill = vec3(.045,.106,.25);
        height += .23;
    } else {
        vec2 sun = point-vec2(-.355*ratio,.746);
        float sunSize = biome > 2.5 ? .07 : .093;
        background += vec3(.31,.19,.06)*max(0.,1.-length(sun)*3.1);
        background = mix(background,vec3(1.,.94,.71),disc(sun,sunSize));
        for (int layer = 0; layer < 3; ++layer) {
            float index = float(layer);
            float lane = point.x+drift*(.62+index*.2)+index*.17;
            vec2 strand = vec2(fract(lane*1.8)-.5,(point.y-.67-index*.079)*19.);
            background = mix(background,vec3(1.,.9,.79),disc(strand,.27)*.42);
        }
    }
    float distantLine = .48+ridge(point.x+drift*.15,.28);
    float closeLine = .33+ridge(point.x+drift*.24,.73);
    background = mix(background,distant,.83*(1.-smoothstep(distantLine,distantLine+.003,height)));
    background = mix(background,nearHill,1.-smoothstep(closeLine,closeLine+.003,height));
    float lowMist = .18+.04*sin(11.*point.x+drift*5.)+.022*sin(point.x*24.-drift*9.);
    background = mix(background,sky,.70*(1.-smoothstep(lowMist,lowMist+.08,point.y)));
    vec2 grid = point*vec2(22.,14.);
    grid.y += .25*sin(floor(grid.x))+clockTime*.21;
    float seed = fract(sin(dot(floor(grid),vec2(17.1,3.5)))*113.1);
    float sparkle = step(.78,seed)*disc(fract(grid)-.5,.032);
    background += accent*sparkle*(.46+.24*sin(clockTime*2.+seed*40.));
    return background*(1.-.42*dot(coord-.5,coord-.5));
}

void main() {
    if (pass < .5) {
        vec3 background = biome < -.5 ? sky : panorama();
        gl_FragColor = vec4(background,0.0);
    } else if (pass < 1.5) {
        vec3 sum = vec3(0.0);
        for (int index=0; index<4; ++index) {
            vec2 offset = vec2(mod(float(index),2.0)-.5,floor(float(index)/2.0)-.5);
            vec4 pixel = texture2D(source,coord+offset*strideUV.xy);
            sum += pixel.rgb*pixel.a;
        }
        gl_FragColor = vec4(sum*.25,1.0);
    } else if (pass < 2.5) {
        vec2 stepUV = strideUV.xy;
        vec3 blur = texture2D(source,coord).rgb*.227027;
        blur += (texture2D(source,coord+stepUV*1.384615).rgb+
                 texture2D(source,coord-stepUV*1.384615).rgb)*.316216;
        blur += (texture2D(source,coord+stepUV*3.230769).rgb+
                 texture2D(source,coord-stepUV*3.230769).rgb)*.070270;
        gl_FragColor = vec4(blur,1.0);
    } else {
        vec3 color = texture2D(source,coord).rgb;
        vec3 glow = texture2D(halo,coord).rgb;
        gl_FragColor = vec4(color+glow*strideUV.z,1.0);
    }
}
)";
}
