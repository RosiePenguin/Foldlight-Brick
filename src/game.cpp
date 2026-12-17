#include "game.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fold {
bool Box::covers(Cell tile) const {
    return tile.col >= pos.col && tile.col < pos.col + width()
        && tile.row >= pos.row && tile.row < pos.row + height();
}

int State::boxAt(Cell tile) const {
    for (int index = 0; index < int(boxes.size()); ++index)
        if (boxes[index].covers(tile)) return index;
    return -1;
}

char Level::at(Cell tile) const {
    if (tile.col < 0 || tile.row < 0 || tile.col >= width() || tile.row >= height()) return '#';
    return grid[tile.row][tile.col];
}

static bool solid(char type) {
    return type == '#' || type == '~' || type == '>' || type == 'R';
}

static std::vector<std::string> lines(const std::string& source) {
    std::istringstream input(source);
    std::vector<std::string> result;
    for (std::string line; std::getline(input, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!line.empty()) result.push_back(line);
    }
    return result;
}

Level parse(const std::string& source) {
    auto data = lines(source);
    if (data.size() < 5) throw std::runtime_error("Missing title, hint or grid");
    Level level;
    level.title = data[0];
    level.hint = data[1];
    level.grid.assign(data.begin() + 2, data.end());
    int starts = 0, exits = 0, switches = 0, bridges = 0;
    for (int row = 0; row < level.height(); ++row) {
        if (int(level.grid[row].size()) != level.width()) throw std::runtime_error("Ragged grid");
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col, row};
            char& token = level.grid[row][col];
            if (token == '@') {
                ++starts;
                level.initial.hero = tile;
                token = '.';
            } else if (std::string("B/\\hv").find(token) != std::string::npos) {
                level.initial.boxes.push_back({token, tile});
                token = '.';
            } else if (token == 'G') {
                ++exits;
                level.exit = tile;
            } else if (token == 's') ++switches;
            else if (token == '=') ++bridges;
            else if (std::string("#.p>R~").find(token) == std::string::npos)
                throw std::runtime_error("Unknown tile");
        }
    }
    if (starts != 1 || exits != 1 || (bridges && !switches))
        throw std::runtime_error("Check hero, exit and switch count");
    for (const auto& box : level.initial.boxes)
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos + Cell{right, down};
                if (level.at(tile) != '.' || tile == level.initial.hero ||
                    &level.initial.boxes.at(level.initial.boxAt(tile)) != &box)
                    throw std::runtime_error("Box footprint overlaps terrain or object");
            }
    return level;
}

static std::string read(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open " + path);
    std::ostringstream data;
    data << input.rdbuf();
    return data.str();
}

std::vector<Level> load(const std::string& directory) {
    std::vector<Level> levels;
    for (const auto& name : lines(read(directory + "/index.txt")))
        levels.push_back(parse(read(directory + "/" + name)));
    if (levels.empty()) throw std::runtime_error("No levels");
    return levels;
}

static void trace(const Level& level, const State& state, Cell start, Signals& signals) {
    Cell direction{1, 0}, here = start;
    int limit = level.width() * level.height() * 4;
    while (limit-- > 0) {
        Cell next = here + direction;
        char type = level.at(next);
        signals.rays.push_back({here, next});
        if (type == 'R') {
            if (std::find(signals.lit.begin(), signals.lit.end(), next) == signals.lit.end())
                signals.lit.push_back(next);
            break;
        }
        if (type == '#' || type == '>' || type == 'G') break;
        int index = state.boxAt(next);
        if (index >= 0) {
            char kind = state.boxes[index].kind;
            if (kind == '/') direction = {-direction.row, -direction.col};
            else if (kind == '\\') direction = {direction.row, direction.col};
            else break;
        }
        here = next;
    }
}

Signals evaluate(const Level& level, const State& state) {
    Signals signals;
    int switches = 0, pressed = 0;
    for (int row = 0; row < level.height(); ++row)
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col, row};
            char type = level.at(tile);
            if (type == '>') trace(level, state, tile, signals);
            if (type == 'R' || type == 'p' || type == 's') ++signals.total;
            if (type == 'p' && state.boxAt(tile) >= 0) ++signals.active;
            if (type == 's') {
                ++switches;
                if (state.boxAt(tile) >= 0) ++pressed;
            }
        }
    signals.bridge = switches > 0 && switches == pressed;
    signals.active += int(signals.lit.size()) + pressed;
    return signals;
}

bool advance(const Level& level, State& state, char action) {
    Cell delta;
    switch (action) {
        case 'U': delta = {0,-1}; break;
        case 'D': delta = {0, 1}; break;
        case 'L': delta = {-1,0}; break;
        case 'R': delta = { 1,0}; break;
        default: return false;
    }
    if (state.hero == level.exit) return false;
    auto signals = evaluate(level, state);
    auto blocked = [&](Cell tile) {
        char type = level.at(tile);
        return solid(type) || (type == '=' && !signals.bridge) || (type == 'G' && !signals.open());
    };
    Cell target = state.hero + delta;
    if (blocked(target)) return false;
    int index = state.boxAt(target);
    State candidate = state;
    if (index >= 0) {
        auto& box = candidate.boxes[index];
        if ((box.kind == 'h' && delta.row) || (box.kind == 'v' && delta.col)) return false;
        box.pos = box.pos + delta;
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos + Cell{right, down};
                int other = state.boxAt(tile);
                if (blocked(tile) || tile == level.exit || (other >= 0 && other != index)) return false;
            }
    }
    candidate.hero = target;
    if (signals.bridge && !evaluate(level, candidate).bridge) {
        for (int row = 0; row < level.height(); ++row)
            for (int col = 0; col < level.width(); ++col) {
                Cell tile{col, row};
                if (level.at(tile) == '=' && (tile == target || candidate.boxAt(tile) >= 0)) return false;
            }
    }
    state = candidate;
    return true;
}

bool Game::move(char action) {
    State before = state;
    if (!advance(level, state, action)) return false;
    history.push_back(before);
    return true;
}

bool Game::undo() {
    if (history.empty()) return false;
    state = history.back();
    history.pop_back();
    return true;
}

void Game::reset() {
    state = level.initial;
    history.clear();
}
}
