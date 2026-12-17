#include "game.hpp"
#include <iostream>
#include <queue>
#include <set>
#include <stdexcept>

using namespace fold;

static void check(bool ok, const std::string& why) {
    if (!ok) throw std::runtime_error(why);
}

static std::vector<int> key(const State& state) {
    std::vector<int> positions{state.hero.col, state.hero.row};
    for (auto& box : state.boxes) {
        positions.push_back(box.pos.col);
        positions.push_back(box.pos.row);
    }
    return positions;
}

static std::string solve(const Level& level) {
    std::queue<std::pair<State, std::string>> queue;
    std::set<std::vector<int>> seen;
    queue.push({level.initial, ""});
    seen.insert(key(level.initial));
    while (!queue.empty()) {
        auto [state, path] = queue.front();
        queue.pop();
        if (state.hero == level.exit) return path;
        for (char action : std::string("UDLR")) {
            State next = state;
            if (advance(level, next, action) && seen.insert(key(next)).second)
                queue.push({next, path + action});
        }
        check(seen.size() < 250000, "Search limit reached in " + level.title);
    }
    throw std::runtime_error("No solution in " + level.title);
}

static void mechanics() {
    Game gate(parse("gate\ntest\n#####\n#@Gp#\n#####\n"));
    check(!gate.move('R') && gate.history.empty(), "Locked door");
    Game seals(parse("both\ntest\n########\n#@Bp.pG#\n########"));
    check(seals.move('R') && !evaluate(seals.level, seals.state).open(), "Partial pressure");
    Game plates(parse("seal\ntest\n#######\n#@Bp.G#\n#######"));
    check(plates.move('R') && evaluate(plates.level, plates.state).open(), "Open door");
    check(plates.move('R') && !evaluate(plates.level, plates.state).open(), "Release plate");
    Game rail(parse("rail\ntest\n######\n#..@.#\n#.h..G\n######"));
    check(!rail.move('D'), "Perpendicular push at tail");
    Game end(parse("wall\ntest\n######\n#@h.#G\n######"));
    check(!end.move('R'), "Far end collision");
    Game laser(parse("ray\ntest\n>..\\#\n@..R#\n...G#"));
    check(evaluate(laser.level, laser.state).open(), "Backslash");
    Game block(parse("beam\ntest\n>BR##\n@..G#\n#####"));
    check(!evaluate(block.level, block.state).open(), "Opaque box");
    Game bridge(parse("fold\ntest\n#####\n#@=G#\n#.s.#"));
    check(!bridge.move('R'), "Gap");
    bool rejected = false;
    try { parse("bad\ntest\n#####\n#@hG#\n#####"); }
    catch (const std::runtime_error&) { rejected = true; }
    check(rejected, "Reject overlap");
}

int main(int argc, char** argv) try {
    mechanics();
    for (const Level& level : load(argc > 1 ? argv[1] : "levels")) {
        Game game(level);
        check(!evaluate(level, game.state).open(), "Door starts open");
        std::string path = solve(level);
        for (char action : path) check(game.move(action), "Replay failed");
        check(game.won() && !game.move('U'), "Victory");
        while (game.undo()) {}
        check(key(game.state) == key(level.initial), "Undo");
        game.move(path.front());
        game.reset();
        check(game.history.empty() && key(game.state) == key(level.initial), "Reset");
        std::cout << level.title << "  " << path.size() << "  " << path << '\n';
    }
    std::cout << "All checks passed\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
