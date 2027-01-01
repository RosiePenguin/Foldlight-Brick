#pragma once
#include "game.hpp"
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <sstream>
#include <utility>

namespace fold {

enum class Screen { play, menu, stages, controls, solutions, replay };

struct ReplayFrame {
    State state;
    std::vector<GuardState> guards;
    std::vector<Coin> coins;
    int health, coinCount;
    float invulnerable;
    size_t steps;
    float duration;

    ReplayFrame(const Game& game, float seconds)
        : state(game.state), guards(game.guards), coins(game.coins), health(game.health),
          coinCount(game.coinCount), invulnerable(game.invulnerable),
          steps(game.history.size()), duration(seconds) {}

    void apply(Game& game) const {
        game.state = state;
        game.guards = guards;
        game.coins = coins;
        game.health = health;
        game.coinCount = coinCount;
        game.invulnerable = invulnerable;
    }
};

struct Overlay {
    Screen screen = Screen::play;
    int cursor = 0;
    const std::vector<Level>* levels = nullptr;
    const std::vector<bool>* cleared = nullptr;
    std::vector<int> solutionStages;
    int resume = 0;
    float replayPosition = 0.f;
    int replayEnd = 0;
    float replaySpeed = 1.f;
    bool replayPaused = false;
    bool referenceReplay = false;
    bool inspect = false;
    float animationPhase = 1.f;
    std::optional<Cell> blocked;
    float bump = 0.f;
};

struct Progress {
    std::string path;
    std::vector<bool> cleared;
    std::string moves;
    int stage = 0;

    explicit Progress(int count) : cleared(count,false) {
        char* folder = SDL_GetPrefPath("Foldlight","Brick");
        if (!folder) return;
        path = std::string(folder)+"progress.txt";
        SDL_free(folder);
        SDL_RWops* file = SDL_RWFromFile(path.c_str(),"rb");
        if (!file) return;
        std::string contents(16384,'\0');
        contents.resize(SDL_RWread(file,contents.data(),1,contents.size()));
        SDL_RWclose(file);
        std::istringstream input(contents);
        std::string stamp, flags;
        int savedStage = 0;
        if (!(input >> stamp >> savedStage >> flags)
            || (stamp != "FOLDLIGHT1" && stamp != "FOLDLIGHT2" && stamp != "FOLDLIGHT3")
            || savedStage < 0 || flags.find_first_not_of("01") != std::string::npos) return;
        // Earlier save formats used different stage orders.
        constexpr int version1ToNew[] = {0,7,2,3,1,4,6,8,5,10,11,9,12,13,14,15,16,17,18,19};
        constexpr int version2ToNew[] = {0,2,3,1,4,6,8,5,7,9,10,11,12,13,14,15,16,17,18,19};
        auto newIndex = [&](int index) {
            if (index < int(sizeof(version1ToNew)/sizeof(version1ToNew[0]))) {
                if (stamp == "FOLDLIGHT1") return version1ToNew[index];
                if (stamp == "FOLDLIGHT2") return version2ToNew[index];
            }
            return index;
        };
        stage = std::min(newIndex(savedStage),count-1);
        for (size_t index = 0; index < std::min(flags.size(),cleared.size()); ++index) {
            int target = newIndex(int(index));
            if (target < count) cleared[target] = flags[index] == '1';
        }
        if (newIndex(savedStage) == stage && (input >> moves) && moves.find_first_not_of("UDLRF") != std::string::npos)
            moves.clear();
    }

    bool save() const {
        if (path.empty()) return false;
        std::string data = "FOLDLIGHT3 "+std::to_string(stage)+" ";
        for (bool flag : cleared) data += flag ? '1' : '0';
        data += "\n"+moves+"\n";
        SDL_RWops* file = SDL_RWFromFile(path.c_str(),"wb");
        if (!file) return false;
        size_t written = SDL_RWwrite(file,data.data(),1,data.size());
        return SDL_RWclose(file) == 0 && written == data.size();
    }
};

enum class Cue { step, push, seal, gate, rotate, dock, blocked, coin, hit, caught, clear };

class Audio {
    SDL_AudioDeviceID device = 0;
    static constexpr int sampleRate = 22050;

public:
    Audio() {
        if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return;
        SDL_AudioSpec format{}, obtained{};
        format.freq = sampleRate;
        format.format = AUDIO_S16SYS;
        format.channels = 1;
        format.samples = 512;
        device = SDL_OpenAudioDevice(nullptr,0,&format,&obtained,0);
        if (device) SDL_PauseAudioDevice(device,0);
    }
    ~Audio() {
        if (device) SDL_CloseAudioDevice(device);
    }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    void play(Cue cue) const {
        if (!device) return;
        if (SDL_GetQueuedAudioSize(device) > sampleRate/5*sizeof(std::int16_t)) SDL_ClearQueuedAudio(device);
        struct Voice { float from, to, time, gain, harmonic; };
        static constexpr Voice voices[] = {
            {185,112,.062f,.09f,.25f}, {133,65,.113f,.14f,.45f},
            {490,840,.21f,.13f,.23f}, {350,1047,.34f,.17f,.38f},
            {93,47,.42f,.19f,.72f}, {88,198,.19f,.16f,.48f},
            {147,103,.09f,.10f,.44f}, {740,1175,.15f,.13f,.22f},
            {75,45,.16f,.17f,.62f}, {150,46,.43f,.19f,.65f},
            {523,1047,.43f,.17f,.18f}
        };
        Voice voice = voices[static_cast<unsigned>(cue)];
        const int length = int(voice.time*sampleRate);
        std::vector<std::int16_t> samples(length);
        float phase = 0.f;
        for (int index = 0; index < length; ++index) {
            float portion = float(index)/length;
            phase += 6.2831853f*(voice.from+(voice.to-voice.from)*portion)/sampleRate;
            float envelope = std::min(1.f,index/90.f)*(1.f-portion)*(1.f-portion);
            float wave = std::sin(phase)+voice.harmonic*std::sin(phase*(cue == Cue::caught ? 1.4f : 2.f));
            samples[index] = std::int16_t(24000.f*voice.gain*envelope*wave);
        }
        SDL_QueueAudio(device,samples.data(),Uint32(samples.size()*sizeof(std::int16_t)));
    }
};

inline float animationDuration(const State& previous, const State& current) {
    if (previous.fold != current.fold) return .78f;
    for (size_t index = 0; index < current.boxes.size(); ++index)
        if (!(previous.boxes[index].pos == current.boxes[index].pos)) return .19f;
    return .12f;
}
}
