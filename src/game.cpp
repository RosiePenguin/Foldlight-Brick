#include "game.hpp"
#include <algorithm>
#include <fstream>
#include <queue>
#include <random>
#include <sstream>
#include <stdexcept>

namespace fold {
static Cell rotate(Cell tile, Cell pivot, int quarter) {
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

bool State::lightSealActive(Cell tile, char seal) const {
    // The shrine sun shines from the west. Only boxes cast puzzle shadows,
    // even when the GPU shadow map is disabled or the camera has turned.
    if (boxAt(tile) >= 0) return false;
    bool shaded = boxAt(tile+Cell{-1,0}) >= 0;
    return (seal == 'M' && shaded) || (seal == 'S' && !shaded);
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
    while (gridStart < int(data.size())) {
        std::istringstream spec(data[gridStart]);
        std::string tag;
        spec >> tag;
        if (tag == "FOLD") {
            if (level.fold.enabled
                || !(spec >> level.fold.x >> level.fold.y >> level.fold.width >> level.fold.height
                     >> level.fold.pivot.col >> level.fold.pivot.row)
                || level.fold.width < 1 || level.fold.height < 1)
                throw std::runtime_error("Invalid FOLD specification");
            level.fold.enabled = true;
        } else if (tag == "SOLUTION") {
            std::string extra;
            if (!level.solution.empty() || !(spec >> level.solution)
                || level.solution.find_first_not_of("UDLRF") != std::string::npos || (spec >> extra))
                throw std::runtime_error("Invalid SOLUTION in " + level.title);
        } else if (tag == "GUARD") {
            Patrol patrol;
            if (!(spec >> patrol.secondsPerTile) || patrol.secondsPerTile < .15f)
                throw std::runtime_error("Invalid GUARD specification");
            std::vector<Cell> waypoints;
            for (Cell tile; spec >> tile.col >> tile.row;) waypoints.push_back(tile);
            if (waypoints.size() < 2) throw std::runtime_error("Guard needs two waypoints");
            patrol.path.push_back(waypoints.front());
            for (size_t index = 1; index < waypoints.size(); ++index) {
                Cell from = waypoints[index-1], to = waypoints[index];
                if (from.col != to.col && from.row != to.row)
                    throw std::runtime_error("Guard waypoints must be orthogonal");
                Cell step{(to.col > from.col) - (to.col < from.col),
                          (to.row > from.row) - (to.row < from.row)};
                int distance = std::abs(to.col-from.col)+std::abs(to.row-from.row);
                if (distance == 0) throw std::runtime_error("Repeated guard waypoint");
                for (int count = 1; count <= distance; ++count)
                    patrol.path.push_back(from+Cell{step.col*count,step.row*count});
            }
            level.guards.push_back(patrol);
        } else break;
        ++gridStart;
    }
    if (int(data.size()) < gridStart+3) throw std::runtime_error("Missing grid");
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
            } else if (std::string("B/\\hvr123*").find(token) != std::string::npos) {
                level.initial.boxes.push_back({token,tile,0});
                token = '.';
            } else if (token == 'G') {
                ++exits;
                level.exit = tile;
            } else if (token == 's') ++switches;
            else if (token == '=') ++bridges;
            else if (token == 'M' || token == 'S') level.hasLightSeals = true;
            else if (std::string("#.p>R<~:*abc").find(token) == std::string::npos)
                throw std::runtime_error("Unknown tile");
            if (token == '>') level.emitterDirections[level.key(tile)] = {1,0};
            if (token == '<') level.emitterDirections[level.key(tile)] = {-1,0};
        }
    }
    if (starts != 1 || exits != 1 || (bridges && !switches))
        throw std::runtime_error("Check hero, exit and switch count");
    for (const auto& box : level.initial.boxes)
        for (int down = 0; down < box.height(); ++down)
            for (int right = 0; right < box.width(); ++right) {
                Cell tile = box.pos+Cell{right,down};
                if (level.at(tile) != '.' || tile == level.initial.hero
                    || &level.initial.boxes.at(level.initial.boxAt(tile)) != &box)
                    throw std::runtime_error("Box footprint overlaps terrain or object");
            }
    for (const Patrol& patrol : level.guards) {
        for (Cell tile : patrol.path) {
            if (level.at(tile) != '.' || tile == level.initial.hero
                || level.initial.boxAt(tile) >= 0)
                throw std::runtime_error("Guard route overlaps terrain or object at "
                    +std::to_string(tile.col)+","+std::to_string(tile.row));
        }
    }
    return level;
}

Cell foldedCell(const Level& base, Cell tile, int fold) {
    return base.inFold(tile) ? rotate(tile,base.fold.pivot,fold) : tile;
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
            Cell target = rotate(source,base.fold.pivot,fold);
            if (target.col < 0 || target.row < 0 || target.col >= base.width() || target.row >= base.height())
                throw std::runtime_error("Fold leaves map");
            if (!base.inFold(target) && base.at(target) != '~')
                throw std::runtime_error("Fold overlaps fixed terrain");
            result.grid[target.row][target.col] = base.at(source);
            result.foldCells[result.key(target)] = true;
        }
    if (base.inFold(base.exit)) result.exit = rotate(base.exit,base.fold.pivot,fold);
    for (const auto& item : base.emitterDirections) {
        Cell source{item.first%base.width(),item.first/base.width()};
        Cell direction = item.second;
        Cell target = source;
        if (base.inFold(source)) {
            target = rotate(source,base.fold.pivot,fold);
            direction = rotate(direction,{0,0},fold);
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
    for (const auto& name : lines(read(directory+"/index.txt"))) {
        Level level = parse(read(directory+"/"+name));
        level.coinsEnabled = levels.size() >= 10;
        levels.push_back(level);
    }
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
            if (type == 'M') {
                ++signals.moons;
                if (state.lightSealActive(tile,type)) ++signals.shadedMoons;
            }
            if (type == 'S') {
                ++signals.suns;
                if (state.lightSealActive(tile,type)) ++signals.litSuns;
            }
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
    signals.total += signals.moons+signals.suns;
    signals.active += int(signals.lit.size())+pressed+signals.shadedMoons+signals.litSuns;
    return signals;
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
        Cell first = rotate(old.pos,base.fold.pivot,quarter);
        int minCol = first.col, minRow = first.row;
        for (int down = 0; down < old.height(); ++down)
            for (int right = 0; right < old.width(); ++right) {
                Cell tile = rotate(old.pos+Cell{right,down},base.fold.pivot,quarter);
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
                    || type == 'M' || type == 'S'
                    || type == 'a' || type == 'b' || type == 'c';
                int other = candidate.boxAt(tile);
                if (!floor || tile == candidate.hero || (other >= 0 && other != index)) return false;
            }
    }
    state = candidate;
    return true;
}

void Game::resetCoins() {
    coinCount = 0;
    coins.clear();
    if (!level.coinsEnabled) return;
    std::vector<Cell> available;
    for (int row = 0; row < level.height(); ++row)
        for (int col = 0; col < level.width(); ++col) {
            Cell tile{col,row};
            if (level.at(tile) == '.' && !(tile == level.initial.hero)
                && level.initial.boxAt(tile) < 0)
                available.push_back(tile);
        }
    static std::mt19937 random(std::random_device{}());
    std::shuffle(available.begin(),available.end(),random);
    int count = std::min(coinsPerLevel,int(available.size()));
    for (int index = 0; index < count; ++index) coins.push_back({available[index],false});
}

void Game::collectCoins() {
    if (!level.coinsEnabled) return;
    for (Coin& coin : coins) {
        if (!coin.collected && foldedCell(level,coin.pos,state.fold) == state.hero) {
            coin.collected = true;
            ++coinCount;
        }
    }
}

GuardPose Game::guardPose(size_t guardIndex) const {
    const GuardState& guard = guards.at(guardIndex);
    const Patrol& patrol = level.guards.at(guardIndex);
    int last = int(patrol.path.size())-1;
    int next = std::clamp(guard.index+guard.direction,0,last);
    return {foldedCell(level,patrol.path[guard.index],state.fold),
            foldedCell(level,patrol.path[next],state.fold),guard.phase,guard.waiting};
}

void Game::tick(float seconds) {
    invulnerable = std::max(0.f,invulnerable-seconds);
    if (level.guards.empty() || gameOver() || won() || seconds <= 0) return;
    Level map = current();
    for (size_t guardIndex = 0; guardIndex < guards.size(); ++guardIndex) {
        GuardState& guard = guards[guardIndex];
        const Patrol& patrol = level.guards[guardIndex];
        if (guard.waiting) continue;
        auto crossesEdge = [&](int from, int to) {
            return level.fold.enabled
                && level.inFold(patrol.path[from]) != level.inFold(patrol.path[to]);
        };
        auto blocked = [&](Cell baseTile) {
            Cell tile = foldedCell(level,baseTile,state.fold);
            char type = map.at(tile);
            return solid(type) || type == '=' || type == 'G' || state.boxAt(tile) >= 0;
        };
        int last = int(patrol.path.size())-1;
        if (guard.index == 0) guard.direction = 1;
        else if (guard.index == last) guard.direction = -1;
        int target = guard.index+guard.direction;
        if (state.fold != 0 && target >= 0 && target <= last && crossesEdge(guard.index,target)) {
            // A rotated island disconnects the route: bounce back into the current section.
            guard.direction = -guard.direction;
            if (guard.phase >= .5f) guard.index = target;
            guard.phase = 0;
            target = guard.index+guard.direction;
            if (target < 0 || target > last) continue;
        }
        if (target >= 0 && target <= last && blocked(patrol.path[target])) {
            if (guard.phase > 0) {
                // Reverse within the current segment without entering the box tile.
                guard.index = target;
                guard.direction = -guard.direction;
                guard.phase = 1-guard.phase;
            } else {
                int blockedDirection = guard.direction;
                guard.direction = -guard.direction;
                target = guard.index+guard.direction;
                if (target < 0 || target > last || blocked(patrol.path[target])
                    || (state.fold != 0 && crossesEdge(guard.index,target))) {
                    guard.direction = blockedDirection;
                    guard.phase = 0;
                    continue;
                }
            }
        }
        guard.phase += seconds/patrol.secondsPerTile;
        int turns = 0;
        while (guard.phase >= 1.f && turns++ < 64) {
            guard.phase -= 1.f;
            int next = guard.index+guard.direction;
            if (next < 0 || next > last) {
                guard.direction = -guard.direction;
                next = guard.index+guard.direction;
            }
            if (state.fold != 0 && crossesEdge(guard.index,next)) {
                guard.direction = -guard.direction;
                guard.phase = 0;
                break;
            }
            if (blocked(patrol.path[next])) {
                int blockedDirection = guard.direction;
                guard.direction = -guard.direction;
                next = guard.index+guard.direction;
                if (next < 0 || next > last || blocked(patrol.path[next])
                    || (state.fold != 0 && crossesEdge(guard.index,next))) {
                    guard.direction = blockedDirection;
                    guard.phase = 0;
                    break;
                }
            }
            guard.index = next;
            if (guard.index == 0) guard.direction = 1;
            if (guard.index == last) guard.direction = -1;
        }
    }
}

bool Game::touchGuard(const State& previous, float heroProgress) {
    if (level.guards.empty() || gameOver() || won()) return false;
    float heroCol = previous.hero.col+(state.hero.col-previous.hero.col)*heroProgress;
    float heroRow = previous.hero.row+(state.hero.row-previous.hero.row)*heroProgress;
    bool damaged = false;
    for (size_t index = 0; index < guards.size(); ++index) {
        GuardPose pose = guardPose(index);
        float guardCol = pose.from.col+(pose.to.col-pose.from.col)*pose.portion;
        float guardRow = pose.from.row+(pose.to.row-pose.from.row)*pose.portion;
        float distanceCol = heroCol-guardCol, distanceRow = heroRow-guardRow;
        float distance = distanceCol*distanceCol+distanceRow*distanceRow;
        GuardState& guard = guards[index];
        if (guard.waiting) {
            if (distance > .75f*.75f) guard.waiting = false;
            continue;
        }
        if (distance > .56f*.56f) continue;
        guard.waiting = true;
        --health;
        invulnerable = .45f;
        damaged = true;
        if (gameOver()) break;
    }
    return damaged;
}

bool Game::move(char action) {
    if (gameOver()) return false;
    State before = state;
    Level map = current();
    if (!advance(map,state,action)) return false;
    history.push_back(before);
    collectCoins();
    return true;
}

bool Game::foldRoom() {
    if (gameOver()) return false;
    for (size_t index = 0; index < guards.size(); ++index) {
        GuardState& guard = guards[index];
        const Patrol& patrol = level.guards[index];
        int next = guard.index+guard.direction;
        if (guard.phase > 0 && next >= 0 && next < int(patrol.path.size())
            && level.inFold(patrol.path[guard.index]) != level.inFold(patrol.path[next])) {
            if (guard.phase >= .5f) guard.index = next;
            guard.phase = 0;
            if (guard.index == 0) guard.direction = 1;
            else if (guard.index == int(patrol.path.size())-1) guard.direction = -1;
        }
    }
    State before = state;
    if (!toggleFold(level,state)) return false;
    history.push_back(before);
    return true;
}

bool Game::undo() {
    if (gameOver() || history.empty()) return false;
    state = history.back();
    history.pop_back();
    return true;
}

void Game::reset() {
    state = level.initial;
    history.clear();
    health = maxHealth;
    guards.assign(level.guards.size(),{});
    invulnerable = 0;
    resetCoins();
}
}
