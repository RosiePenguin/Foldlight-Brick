#pragma once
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
    int width() const { return kind == 'h' ? 2 : 1; }
    int height() const { return kind == 'v' ? 2 : 1; }
    bool covers(Cell tile) const;
};

struct State {
    Cell hero;
    std::vector<Box> boxes;
    int boxAt(Cell tile) const;
};

struct Level {
    std::string title, hint;
    std::vector<std::string> grid;
    State initial;
    Cell exit;
    int width() const { return int(grid.front().size()); }
    int height() const { return int(grid.size()); }
    char at(Cell tile) const;
};
Level parse(const std::string& source);
std::vector<Level> load(const std::string& directory);

struct Ray { Cell from, to; };
struct Signals {
    std::vector<Ray> rays;
    std::vector<Cell> lit;
    int active = 0, total = 0;
    bool bridge = false;
    bool open() const { return active == total; }
};
Signals evaluate(const Level& level, const State& state);
bool advance(const Level& level, State& state, char action);
struct Game {
    Level level;
    State state;
    std::vector<State> history;
    explicit Game(const Level& map) : level(map), state(map.initial) {}
    bool won() const { return state.hero == level.exit; }
    bool move(char action);
    bool undo();
    void reset();
};
}
