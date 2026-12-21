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

struct Level {
    std::string title, hint;
    std::vector<std::string> grid;
    State initial;
    Cell exit;
    std::vector<Cell> hunterSpawns;
    FoldSpec fold;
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
Cell rotateCell(Cell tile, Cell pivot, int quarter);
bool toggleFold(const Level& base, State& state);

struct Ray { Cell from, to; };
struct Signals {
    std::vector<Ray> rays;
    std::vector<Cell> lit;
    int active = 0, total = 0;
    bool bridge = false;
    bool open() const { return active == total; }
};
Signals evaluate(const Level& level, const State& state);
Cell pursuitStep(const Level& level, const State& state, const Signals& signals,
                 Cell hunter, const std::vector<bool>& occupied);
bool advance(const Level& level, State& state, char action);
struct Game {
    Level level;
    State state;
    std::vector<State> history;
    explicit Game(const Level& map) : level(map), state(map.initial) {}
    Level current() const { return foldedLevel(level,state.fold); }
    bool won() const { return state.hero == current().exit; }
    bool move(char action);
    bool foldRoom();
    bool undo();
    void reset();
};
}
