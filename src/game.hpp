#pragma once
#include <map>
#include <string>
#include <vector>

namespace fold {
struct Cell {
    int col = 0, row = 0;
    Cell operator+(Cell delta) const { return {col + delta.col, row + delta.row}; }
    bool operator==(Cell other) const { return col == other.col && row == other.row; }
};

struct Box {
    char kind;
    Cell pos;
    int turns = 0;
    int width() const { return kind == 'h' ? 2 : 1; }
    int height() const { return kind == 'v' ? 2 : 1; }
    bool covers(Cell tile) const;
};

struct State {
    Cell hero;
    std::vector<Box> boxes;
    int fold = 0;
    Cell facing{0,1};
    int boxAt(Cell tile) const;
    bool lightSealActive(Cell tile, char seal) const;
};

struct FoldSpec {
    bool enabled = false;
    int x = 0, y = 0, width = 0, height = 0;
    Cell pivot;
    bool contains(Cell tile) const {
        return enabled && tile.col >= x && tile.col < x+width
            && tile.row >= y && tile.row < y+height;
    }
};

struct Patrol {
    std::vector<Cell> path;
    float secondsPerTile = .7f;
    bool enabled() const { return path.size() > 1; }
};
struct GuardPose {
    Cell from, to;
    float portion = 0;
    bool waiting = false;
};
struct GuardState {
    int index = 0, direction = 1;
    float phase = 0;
    bool waiting = false;
};
struct Coin {
    Cell pos;
    bool collected = false;
};

struct Level {
    std::string title, hint, solution;
    std::vector<std::string> grid;
    State initial;
    Cell exit;
    FoldSpec fold;
    std::vector<Patrol> guards;
    bool hasLightSeals = false;
    bool coinsEnabled = false;
    std::vector<bool> foldCells;
    std::map<int,Cell> emitterDirections;
    int width() const { return int(grid.front().size()); }
    int height() const { return int(grid.size()); }
    int key(Cell tile) const { return tile.row*width()+tile.col; }
    bool inFold(Cell tile) const {
        int index = key(tile);
        return index >= 0 && index < int(foldCells.size()) && foldCells[index];
    }
    Cell emitterDirection(Cell tile) const {
        auto found = emitterDirections.find(key(tile));
        return found == emitterDirections.end() ? Cell{1,0} : found->second;
    }
    char at(Cell tile) const;
};
Level parse(const std::string& source);
std::vector<Level> load(const std::string& directory);
Level foldedLevel(const Level& base, int fold);
Cell foldedCell(const Level& base, Cell tile, int fold);
bool toggleFold(const Level& base, State& state);

struct Ray { Cell from, to; };
struct Signals {
    std::vector<Ray> rays;
    std::vector<Cell> lit;
    int active = 0, total = 0;
    int moons = 0, shadedMoons = 0, suns = 0, litSuns = 0;
    bool bridge = false;
    bool open() const { return active == total; }
};
Signals evaluate(const Level& level, const State& state);
bool advance(const Level& level, State& state, char action);
struct Game {
    static constexpr int maxHealth = 3;
    static constexpr int coinsPerLevel = 8;
    Level level;
    State state;
    std::vector<State> history;
    int health = maxHealth, coinCount = 0;
    std::vector<GuardState> guards;
    std::vector<Coin> coins;
    float invulnerable = 0;
    explicit Game(const Level& map) : level(map), state(map.initial), guards(map.guards.size()) {
        resetCoins();
    }
    Level current() const { return foldedLevel(level,state.fold); }
    bool won() const { return state.hero == current().exit; }
    bool gameOver() const { return health <= 0; }
    GuardPose guardPose(size_t index) const;
    void resetCoins();
    void collectCoins();
    void tick(float seconds);
    bool touchGuard(const State& previous, float heroProgress);
    bool move(char action);
    bool foldRoom();
    bool undo();
    void reset();
};
}
