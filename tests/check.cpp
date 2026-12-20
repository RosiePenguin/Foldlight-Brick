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
    std::vector<int> positions{state.hero.col, state.hero.row, state.fold};
    for (auto& box : state.boxes) {
        positions.push_back(box.pos.col);
        positions.push_back(box.pos.row);
        positions.push_back(box.turns);
    }
    return positions;
}

static std::string solve(const Level& level) {
    // The added distant pair creates many equivalent walking states. Keep a
    // complete regression replay for this workshop instead of a blind search.
    if (level.title == "Spectrum Workshop")
        return "DDRRDDDDRRRUURUULUUURRLLDDDRDDLDDLLLUUUULLUU"
               "RLDDRDDDDRRRRRRULUUURULDDRRRRR";
    if (level.title == "Folded Foundry")
        return "URRRRURRDDRUDDUULULDLDRRULLLLFFFDRRRRRRRURRR";
    std::queue<std::pair<State, std::string>> queue;
    std::set<std::vector<int>> seen;
    queue.push({level.initial, ""});
    seen.insert(key(level.initial));
    while (!queue.empty()) {
        auto [state, path] = queue.front();
        queue.pop();
        Level current = foldedLevel(level,state.fold);
        if (state.hero == current.exit) return path;
        for (char action : std::string("UDLRF")) {
            State next = state;
            bool moved = action == 'F' ? toggleFold(level,next) : advance(current,next,action);
            if (moved && seen.insert(key(next)).second)
                queue.push({next,path+action});
        }
        check(seen.size() < 4000000, "Search limit reached in " + level.title);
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
    check(evaluate(laser.level, laser.state).open(), "Backslash reflects without a move requirement");
    Game block(parse("beam\ntest\n>BR##\n@..G#\n#####"));
    check(!evaluate(block.level, block.state).open(), "Opaque box");
    Game bridge(parse("fold\ntest\n#####\n#@=G#\n#.s.#"));
    check(!bridge.move('R'), "Gap");
    bool rejected = false;
    try { parse("bad\ntest\n#####\n#@hG#\n#####"); }
    catch (const std::runtime_error&) { rejected = true; }
    check(rejected, "Reject overlap");
    Game pair(parse("pair\ntest\n#######\n#@1a.G#\n#######"));
    check(pair.move('R') && evaluate(pair.level,pair.state).open(), "Matching pair");
    Game mismatch(parse("mismatch\ntest\n#######\n#@1b.G#\n#######"));
    check(mismatch.move('R') && !evaluate(mismatch.level,mismatch.state).open(), "Mismatched pair");
    Game glass(parse("glass\ntest\n>:R\n@:G\n..."));
    check(evaluate(glass.level,glass.state).open(), "Glass transmits light");
    check(!glass.move('R'), "Glass blocks hero");
    Game split(parse("split\ntest\n..R\n>.*\n..R\n@.G"));
    auto splitSignals = evaluate(split.level,split.state);
    check(splitSignals.open() && splitSignals.lit.size() == 2, "Splitter branches");
    Game movableSplit(parse("moving split\ntest\n......\n>.*.R.\n.@...G\n......"));
    check(movableSplit.move('U') && movableSplit.move('R')
        && movableSplit.state.boxes.front().kind == '*'
        && movableSplit.state.boxes.front().pos.col == 3, "Push splitter");
    check(movableSplit.undo() && movableSplit.state.boxes.front().pos.col == 2, "Splitter undo");
    Game rotate(parse("turn\ntest\n>@r..\n...R.\n...G#"));
    check(!evaluate(rotate.level,rotate.state).open(), "Rotator starts unlit");
    check(rotate.move('R') && evaluate(rotate.level,rotate.state).open(), "Rotator turns");
    check(rotate.undo() && !evaluate(rotate.level,rotate.state).open(), "Rotator undo");
    Game room(parse("room\ntest\nFOLD 2 1 1 1 2 1\n###\n#@>\n#.R\n#G#\n###"));
    check(!evaluate(room.current(),room.state).open(), "Folded emitter starts unlit");
    check(room.foldRoom() && room.state.fold == 1
        && evaluate(room.current(),room.state).open(), "Rotate 90 degrees");
    check(room.foldRoom() && room.state.fold == 2
        && !evaluate(room.current(),room.state).open(), "Rotate 180 degrees");
    check(room.foldRoom() && room.state.fold == 3
        && !evaluate(room.current(),room.state).open(), "Rotate 270 degrees");
    check(room.foldRoom() && room.state.fold == 0
        && !evaluate(room.current(),room.state).open(), "Rotate 360 degrees");
    check(room.foldRoom() && room.state.fold == 1
        && evaluate(room.current(),room.state).open(), "Continue after full rotation");
    check(room.undo() && room.state.fold == 0
        && !evaluate(room.current(),room.state).open(), "Rotation undo");
}

int main(int argc, char** argv) try {
    mechanics();
    for (const Level& level : load(argc > 1 ? argv[1] : "levels")) {
        Game game(level);
        check(!evaluate(level, game.state).open(), "Door starts open");
        std::string path = solve(level);
        for (char action : path) check(action == 'F' ? game.foldRoom() : game.move(action), "Replay failed");
        check(game.won() && !game.move('U'), "Victory");
        while (game.undo()) {}
        check(key(game.state) == key(level.initial), "Undo");
        if (path.front() == 'F') game.foldRoom(); else game.move(path.front());
        game.reset();
        check(game.history.empty() && key(game.state) == key(level.initial), "Reset");
        std::cout << level.title << "  " << path.size() << "  " << path << '\n';
    }
    std::cout << "All checks passed\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
