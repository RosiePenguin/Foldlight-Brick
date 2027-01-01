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
    // The two shrine crates multiply the search space of the optical puzzle.
    if (level.title == "Chromatic Twins")
        return "DDDRDDLDDRUUUDDDDRRRRRRRRRRUULLLLLRRRRR"
               "UUUULLLLLRRRUULRRRDDDDRR";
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
    Game moon(parse("moon\ntest\n########\n#@B.M.G#\n########"));
    check(!evaluate(moon.level,moon.state).open(), "A box two tiles away cannot shade a moon");
    check(moon.move('R') && evaluate(moon.level,moon.state).open(), "Moon opens in the box shadow");
    check(moon.move('R') && !evaluate(moon.level,moon.state).open(), "Do not cover the moon");
    check(moon.undo() && evaluate(moon.level,moon.state).open(), "Undo restores moonlight puzzle");
    moon.reset();
    check(!evaluate(moon.level,moon.state).open(), "Reset removes the shadow");
    Game sun(parse("sun\ntest\n########\n#@BS..G#\n########"));
    check(!evaluate(sun.level,sun.state).open(), "Sun is in shadow");
    check(sun.move('R') && !evaluate(sun.level,sun.state).open(), "Do not cover the sun");
    check(sun.move('R') && evaluate(sun.level,sun.state).open(), "Hero and box to the east do not shade sun");
    Game both(parse("both\ntest\n#########\n#@BM.S.G#\n#########"));
    auto light = evaluate(both.level,both.state);
    check(light.total == 2 && light.shadedMoons == 1 && light.litSuns == 1 && light.open(),
          "Both light seals contribute to the gate");
    check(both.move('R') && !evaluate(both.level,both.state).open(), "Losing one seal closes gate");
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
    Game guard(parse("guard\ntest\nGUARD 0.2 2 1 3 1\nGUARD 0.3 1 2 2 2\n#####\n#@..#\n#...G\n#####"));
    check(guard.health == Game::maxHealth && guard.level.guards.size() == 2
        && guard.level.guards[0].path.size() == 2, "Parse multiple guards");
    check(guard.move('R') && guard.touchGuard(guard.level.initial,1)
        && guard.health == 2 && guard.guards[0].waiting, "Guard contact costs one health and stops");
    GuardState stopped = guard.guards[0];
    guard.tick(.1f);
    check(guard.guards[0].index == stopped.index && guard.guards[0].phase == stopped.phase,
        "Waiting guard stays in place");
    check(!guard.touchGuard(guard.level.initial,1) && guard.health == 2,
        "Waiting guard cannot deal repeated damage");
    State atGuard = guard.state;
    check(guard.move('L') && !guard.touchGuard(atGuard,1) && !guard.guards[0].waiting,
        "Guard resumes after hero moves away");
    State away = guard.state;
    check(guard.move('R') && guard.touchGuard(away,1) && guard.health == 1, "Second hit");
    atGuard = guard.state;
    check(guard.move('L') && !guard.touchGuard(atGuard,1) && !guard.guards[0].waiting,
        "Move away after second hit");
    away = guard.state;
    check(guard.move('R') && guard.touchGuard(away,1) && guard.gameOver(), "Third hit ends game");
    check(!guard.undo() && !guard.move('L'), "Game over requires reset");
    guard.reset();
    check(guard.health == Game::maxHealth && guard.history.empty() && guard.guards.size() == 2
        && guard.guards[0].index == 0 && guard.guards[0].phase == 0
        && !guard.guards[0].waiting, "Reset restores health and all patrols");
    guard.tick(.1f);
    check(guard.guardPose(0).portion > .49f && guard.guardPose(0).portion < .51f,
        "Guard moves with real time");
    guard.tick(.1f);
    check(guard.guards[0].index == 1 && guard.guards[0].direction == -1,
        "Guard turns at route end");
    guard.reset();
    guard.tick(.1f);
    guard.state.boxes.push_back({'B',{3,1},0});
    guard.tick(.01f);
    GuardPose reversed = guard.guardPose(0);
    check(guard.guards[0].direction == -1 && reversed.from.col == 3
        && reversed.to.col == 2 && reversed.portion > .5f,
        "Guard reverses immediately without entering a box tile");
    Level coinMap = parse("coins\ntest\n#####\n#@.G#\n#####");
    coinMap.coinsEnabled = true;
    Game coinGame(coinMap);
    check(coinGame.coins.size() == 1 && coinGame.coinCount == 0, "Generate coins on empty tiles");
    check(coinGame.move('R') && coinGame.coinCount == 1 && coinGame.coins[0].collected,
        "Moving onto a coin collects it");
    coinGame.collectCoins();
    check(coinGame.coinCount == 1, "A collected coin cannot be collected twice");
    check(coinGame.undo() && coinGame.coinCount == 1 && coinGame.coins[0].collected,
        "Undo does not restore collected coins");
    coinGame.reset();
    check(coinGame.coinCount == 0 && coinGame.coins.size() == 1
        && !coinGame.coins[0].collected, "Reset restores coins and clears the counter");
}

int main(int argc, char** argv) try {
    mechanics();
    int chapter = 0;
    const int expectedGuards[] = {0,0,0,0,0,0,0,0,0,0,1,1,2,2,1,2,2,2,1,1};
    for (const Level& level : load(argc > 1 ? argv[1] : "levels")) {
        Game game(level);
        const auto locks = evaluate(level,game.state);
        check(level.hasLightSeals == (chapter == 10 || chapter == 15)
              && locks.moons == int(chapter == 10 || chapter == 15)
              && locks.suns == int(chapter == 15), "Unexpected shrine light seals");
        if (level.hasLightSeals)
            check(!locks.shadedMoons && !locks.litSuns, "Each light seal should need a move");
        check(game.health == Game::maxHealth, "Every level starts with three health");
        check(int(level.guards.size()) == expectedGuards[chapter], "Unexpected guard count");
        for (const Patrol& patrol : level.guards)
            check(patrol.path.size() >= 6, "Patrol route is too short");
        check(level.coinsEnabled == (chapter >= 10), "Coins must only appear in stages 11-20");
        if (level.coinsEnabled) {
            check(int(game.coins.size()) == Game::coinsPerLevel, "Wrong coin count");
            std::set<int> coinTiles;
            for (const Coin& coin : game.coins) {
                check(coinTiles.insert(level.key(coin.pos)).second, "Duplicate coin tile");
                check(level.at(coin.pos) == '.' && !(coin.pos == level.initial.hero)
                    && level.initial.boxAt(coin.pos) < 0, "Coin spawned on an occupied tile");
            }
            Game collected(level);
            collected.state.hero = foldedCell(level,collected.coins.front().pos,0);
            collected.collectCoins();
            check(collected.coinCount == 1, "Stage coin collection failed");
            collected.reset();
            check(collected.coinCount == 0 && int(collected.coins.size()) == Game::coinsPerLevel,
                "Stage reset must reset coins");
        } else check(game.coins.empty() && game.coinCount == 0, "Early stage contains coins");
        ++chapter;
        if (level.title == "Foldlight Omega") {
            const Patrol& patrol = level.guards.front();
            int outside = -1, inside = -1;
            for (int index = 0; index+1 < int(patrol.path.size()); ++index) {
                if (level.inFold(patrol.path[index]) == level.inFold(patrol.path[index+1])) continue;
                if (level.inFold(patrol.path[index])) { inside = index; outside = index+1; }
                else { outside = index; inside = index+1; }
            }
            check(outside >= 0 && inside >= 0, "Omega patrol must cross the island edge");
            Game island(level);
            check(island.foldRoom(), "Rotate Omega with boxes in their correct folded positions");
            island.guards[0].index = inside;
            island.guards[0].direction = outside-inside;
            island.tick(.1f);
            check(island.guards[0].direction == inside-outside
                && island.guards[0].phase > 0 && !island.guards[0].waiting,
                "Guard turns back into the rotated island");
            Cell expected = foldedCell(level,patrol.path[inside],1);
            check(island.guardPose(0).from == expected, "Island guard rotates with the room");
            island.guards[0].index = inside;
            island.guards[0].direction = outside-inside;
            island.guards[0].phase = 0;
            check(island.undo() && island.state.fold == 0, "Restore Omega before reconnecting the route");
            island.tick(.1f);
            check(island.guards[0].direction == outside-inside && island.guards[0].phase > 0,
                "Guard reconnects the full route after the island returns");
            Game crossing(level);
            crossing.guards[0].index = outside;
            crossing.guards[0].direction = inside-outside;
            crossing.guards[0].phase = .25f;
            check(crossing.foldRoom() && crossing.state.fold == 1
                && crossing.guards[0].phase == 0, "Rotation is allowed during an edge crossing");
            crossing.coins = {{patrol.path[inside],false}};
            crossing.state.hero = expected;
            crossing.collectCoins();
            check(crossing.coinCount == 1, "Folded island coin rotates and remains collectible");
        }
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
