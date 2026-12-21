#include "game.hpp"
#include <algorithm>
#include <fstream>
#include <queue>
#include <sstream>
#include <stdexcept>

namespace fold {
Cell rotateCell(Cell tile, Cell pivot, int quarter) {
    quarter = ((quarter%4)+4)%4;
    int col = tile.col-pivot.col, row = tile.row-pivot.row;
    if (quarter == 1) return {pivot.col-row,pivot.row+col};
    if (quarter == 2) return {pivot.col-col,pivot.row-row};
    if (quarter == 3) return {pivot.col+row,pivot.row-col};
    return tile;
}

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
    return type == '#' || type == '~' || type == '>' || type == '<' || type == 'R'
        || type == '*' || type == ':';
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
    int gridStart = 2;
    if (data.size() > 2 && data[2].rfind("FOLD",0) == 0) {
        std::istringstream spec(data[2]);
        std::string tag;
        if (!(spec >> tag >> level.fold.x >> level.fold.y >> level.fold.width >> level.fold.height
              >> level.fold.pivot.col >> level.fold.pivot.row) || tag != "FOLD"
              || level.fold.width < 1 || level.fold.height < 1)
            throw std::runtime_error("Invalid FOLD specification");
        level.fold.enabled = true;
        gridStart = 3;
    }
    if (data.size() < gridStart+3) throw std::runtime_error("Missing grid");
    level.grid.assign(data.begin()+gridStart,data.end());
    level.foldCells.assign(level.width()*level.height(),false);
    int starts = 0, exits = 0, switches = 0, bridges = 0;
    for (int row = 0; row < level.height(); ++row) {
        if (int(level.grid[row].size()) != level.width()) throw std::runtime_error("Ragged grid");
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col,row};
            char& token = level.grid[row][col];
            if (level.fold.contains(tile)) level.foldCells[level.key(tile)] = true;
            if (token == '@') {
                ++starts;
                level.initial.hero = tile;
                token = '.';
            } else if (token == 'M') {
                level.hunterSpawns.push_back(tile);
                token = '.';
            } else if (std::string("B/\\hvr123*").find(token) != std::string::npos) {
                level.initial.boxes.push_back({token,tile,0});
                token = '.';
            } else if (token == 'G') {
                ++exits;
                level.exit = tile;
            } else if (token == 's') ++switches;
            else if (token == '=') ++bridges;
            else if (std::string("#.p>R<~:*abc").find(token) == std::string::npos)
                throw std::runtime_error("Unknown tile");
            if (token == '>') level.emitterDirections[level.key(tile)] = {1,0};
            if (token == '<') level.emitterDirections[level.key(tile)] = {-1,0};
        }
    }
    if (starts != 1 || exits != 1 || (bridges && !switches))
        throw std::runtime_error("Check hero, exit and switch count");
    for (Cell spawn : level.hunterSpawns)
        if (level.initial.boxAt(spawn) >= 0)
            throw std::runtime_error("Hunter spawn overlaps a box");
    for (const auto& box : level.initial.boxes)
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos+Cell{right,down};
                if (level.at(tile) != '.' || tile == level.initial.hero
                    || &level.initial.boxes.at(level.initial.boxAt(tile)) != &box)
                    throw std::runtime_error("Box footprint overlaps terrain or object");
            }
    return level;
}

Level foldedLevel(const Level& base, int fold) {
    if (!base.fold.enabled || fold == 0) return base;
    Level result = base;
    result.foldCells.assign(base.width()*base.height(),false);
    result.emitterDirections.clear();
    for (int row = 0; row < base.height(); ++row)
        for (int col = 0; col < base.width(); ++col)
            if (base.inFold({col,row})) result.grid[row][col] = '~';
    for (int row = 0; row < base.height(); ++row)
        for (int col = 0; col < base.width(); ++col) {
            Cell source{col,row};
            if (!base.inFold(source)) continue;
            Cell target = rotateCell(source,base.fold.pivot,fold);
            if (target.col < 0 || target.row < 0 || target.col >= base.width() || target.row >= base.height())
                throw std::runtime_error("Fold leaves map");
            if (!base.inFold(target) && base.at(target) != '~')
                throw std::runtime_error("Fold overlaps fixed terrain");
            result.grid[target.row][target.col] = base.at(source);
            result.foldCells[result.key(target)] = true;
        }
    if (base.inFold(base.exit)) result.exit = rotateCell(base.exit,base.fold.pivot,fold);
    for (const auto& item : base.emitterDirections) {
        Cell source{item.first%base.width(),item.first/base.width()};
        Cell direction = item.second;
        Cell target = source;
        if (base.inFold(source)) {
            target = rotateCell(source,base.fold.pivot,fold);
            direction = rotateCell(direction,{0,0},fold);
        }
        result.emitterDirections[result.key(target)] = direction;
    }
    return result;
}

static std::string read(const std::string& path) {
    std::ifstream input(path);
    if (!input) throw std::runtime_error("Cannot open "+path);
    std::ostringstream data;
    data << input.rdbuf();
    return data.str();
}

std::vector<Level> load(const std::string& directory) {
    std::vector<Level> levels;
    for (const auto& name : lines(read(directory+"/index.txt")))
        levels.push_back(parse(read(directory+"/"+name)));
    if (levels.empty()) throw std::runtime_error("No levels");
    return levels;
}

static void trace(const Level& level, const State& state, Cell start, Signals& signals) {
    struct Visit { Cell here, direction; };
    std::queue<Visit> pending;
    std::vector<Visit> visited;
    pending.push({start,level.emitterDirection(start)});
    while (!pending.empty()) {
        Visit current = pending.front();
        pending.pop();
        auto seen = std::find_if(visited.begin(),visited.end(),[&](const Visit& item) {
            return item.here == current.here && item.direction == current.direction;
        });
        if (seen != visited.end()) continue;
        visited.push_back(current);
        Cell here = current.here, direction = current.direction;
        Cell next = here+direction;
        char type = level.at(next);
        signals.rays.push_back({here,next});
        if (type == 'R') {
            if (std::find(signals.lit.begin(),signals.lit.end(),next) == signals.lit.end())
                signals.lit.push_back(next);
            continue;
        }
        if (type == '#' || type == '>' || type == '<' || type == 'G') continue;
        if (type == '*') {
            pending.push({next,{-direction.row,direction.col}});
            pending.push({next,{direction.row,-direction.col}});
            continue;
        }
        int index = state.boxAt(next);
        if (index >= 0) {
            const auto& box = state.boxes[index];
            if (box.kind == '*') {
                pending.push({next,{-direction.row,direction.col}});
                pending.push({next,{direction.row,-direction.col}});
                continue;
            }
            bool slash = box.kind == '/' || (box.kind == 'r' && box.turns%2 == 0);
            bool backslash = box.kind == '\\' || (box.kind == 'r' && box.turns%2 == 1);
            if (slash) direction = {-direction.row,-direction.col};
            else if (backslash) direction = {direction.row,direction.col};
            else continue;
        }
        pending.push({next,direction});
    }
}

Signals evaluate(const Level& level, const State& state) {
    Signals signals;
    int switches = 0, pressed = 0;
    for (int row = 0; row < level.height(); ++row)
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col,row};
            char type = level.at(tile);
            if (type == '>' || type == '<') trace(level,state,tile,signals);
            if (type == 'R' || type == 'p' || type == 's' || type == 'a' || type == 'b' || type == 'c')
                ++signals.total;
            if (type == 'p' && state.boxAt(tile) >= 0) ++signals.active;
            if (type == 'a' || type == 'b' || type == 'c') {
                int index = state.boxAt(tile);
                char wanted = char('1'+(type-'a'));
                if (index >= 0 && state.boxes[index].kind == wanted) ++signals.active;
            }
            if (type == 's') {
                ++switches;
                if (state.boxAt(tile) >= 0) ++pressed;
            }
        }
    signals.bridge = switches > 0 && switches == pressed;
    signals.active += int(signals.lit.size())+pressed;
    return signals;
}

Cell pursuitStep(const Level& level, const State& state, const Signals& signals,
                 Cell hunter, const std::vector<bool>& occupied) {
    if (hunter == state.hero) return hunter;
    constexpr Cell neighbors[] = {{0,-1},{-1,0},{0,1},{1,0}};
    struct Visit { Cell tile, firstStep; };
    std::queue<Visit> pending;
    std::vector<bool> visited(level.width()*level.height(),false);
    visited[level.key(hunter)] = true;
    pending.push({hunter,hunter});
    while (!pending.empty()) {
        Visit current = pending.front();
        pending.pop();
        for (Cell direction : neighbors) {
            Cell next = current.tile+direction;
            const char type = level.at(next);
            if (solid(type) || (type == '=' && !signals.bridge) || (type == 'G' && !signals.open())) continue;
            const int index = level.key(next);
            if (occupied[index] || visited[index] || state.boxAt(next) >= 0) continue;
            Cell firstStep = current.tile == hunter ? next : current.firstStep;
            if (next == state.hero) return firstStep;
            visited[index] = true;
            pending.push({next,firstStep});
        }
    }
    return hunter;
}

bool advance(const Level& level, State& state, char action) {
    Cell delta;
    switch (action) {
        case 'U': delta = {0,-1}; break;
        case 'D': delta = {0,1}; break;
        case 'L': delta = {-1,0}; break;
        case 'R': delta = {1,0}; break;
        default: return false;
    }
    if (state.hero == level.exit) return false;
    auto signals = evaluate(level,state);
    auto blocked = [&](Cell tile) {
        char type = level.at(tile);
        return solid(type) || (type == '=' && !signals.bridge) || (type == 'G' && !signals.open());
    };
    Cell target = state.hero+delta;
    if (blocked(target)) return false;
    int index = state.boxAt(target);
    State candidate = state;
    if (index >= 0) {
        auto& box = candidate.boxes[index];
        if ((box.kind == 'h' && delta.row) || (box.kind == 'v' && delta.col)) return false;
        box.pos = box.pos+delta;
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos+Cell{right,down};
                int other = state.boxAt(tile);
                if (blocked(tile) || tile == level.exit || (other >= 0 && other != index)) return false;
            }
        if (box.kind == 'r') box.turns = (box.turns+1)%4;
    }
    candidate.hero = target;
    candidate.facing = delta;
    if (signals.bridge && !evaluate(level,candidate).bridge) {
        for (int row = 0; row < level.height(); ++row)
            for (int col = 0; col < level.width(); ++col) {
                Cell tile{col,row};
                if (level.at(tile) == '=' && (tile == target || candidate.boxAt(tile) >= 0)) return false;
            }
    }
    state = candidate;
    return true;
}

bool toggleFold(const Level& base, State& state) {
    if (!base.fold.enabled) return false;
    Level current = foldedLevel(base,state.fold);
    if (current.inFold(state.hero)) return false;
    int targetFold = (state.fold+1)%4;
    int quarter = 1;
    Level next;
    try { next = foldedLevel(base,targetFold); }
    catch (const std::exception&) { return false; }
    State candidate = state;
    for (int index = 0; index < int(state.boxes.size()); ++index) {
        const auto& old = state.boxes[index];
        bool any = false, all = true;
        for (int down = 0; down < old.height(); ++down)
            for (int right = 0; right < old.width(); ++right) {
                bool inside = current.inFold(old.pos+Cell{right,down});
                any = any || inside;
                all = all && inside;
            }
        if (any && !all) return false;
        if (!any) continue;
        auto& box = candidate.boxes[index];
        Cell first = rotateCell(old.pos,base.fold.pivot,quarter);
        int minCol = first.col, minRow = first.row;
        for (int down = 0; down < old.height(); ++down)
            for (int right = 0; right < old.width(); ++right) {
                Cell tile = rotateCell(old.pos+Cell{right,down},base.fold.pivot,quarter);
                minCol = std::min(minCol,tile.col);
                minRow = std::min(minRow,tile.row);
            }
        box.pos = {minCol,minRow};
        if (box.kind == 'h') box.kind = 'v';
        else if (box.kind == 'v') box.kind = 'h';
        else if (box.kind == '/') box.kind = '\\';
        else if (box.kind == '\\') box.kind = '/';
        else if (box.kind == 'r') box.turns = (box.turns+(quarter > 0 ? 1 : 3))%4;
    }
    candidate.fold = targetFold;
    for (int index = 0; index < int(candidate.boxes.size()); ++index) {
        const auto& box = candidate.boxes[index];
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos+Cell{right,down};
                char type = next.at(tile);
                bool floor = type == '.' || type == 'p' || type == 's'
                    || type == 'a' || type == 'b' || type == 'c';
                int other = candidate.boxAt(tile);
                if (!floor || tile == candidate.hero || (other >= 0 && other != index)) return false;
            }
    }
    state = candidate;
    return true;
}

bool Game::move(char action) {
    State before = state;
    Level map = current();
    if (!advance(map,state,action)) return false;
    history.push_back(before);
    return true;
}

bool Game::foldRoom() {
    State before = state;
    if (!toggleFold(level,state)) return false;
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
