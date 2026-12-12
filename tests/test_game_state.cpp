#include <catch2/catch_test_macros.hpp>

#include "core/GameState.hpp"

#include <algorithm>
#include <stdexcept>

using namespace tetris::core;

// Pieces are random, so these tests only check things that are true
// for every tetromino type.

namespace {

int countFilled(const Board& b)
{
    int n = 0;
    for (int r = 0; r < b.rows(); ++r) {
        for (int c = 0; c < b.cols(); ++c) {
            if (b.cell(r, c) == CellState::Filled) ++n;
        }
    }
    return n;
}

int minCol(const Tetromino& t)
{
    int m = t.blocks()[0].col;
    for (const auto& p : t.blocks()) m = std::min(m, p.col);
    return m;
}

int maxCol(const Tetromino& t)
{
    int m = t.blocks()[0].col;
    for (const auto& p : t.blocks()) m = std::max(m, p.col);
    return m;
}

bool samePosition(const Tetromino& a, const Tetromino& b)
{
    return a.type() == b.type()
        && a.rotation() == b.rotation()
        && a.origin().row == b.origin().row
        && a.origin().col == b.origin().col;
}

// Hard-drops pieces (without moving them) until the game ends.
// All pieces stack in the middle, so no line is ever cleared and the
// game must end after at most rows * cols / 4 pieces.
void playUntilGameOver(GameState& g)
{
    for (int i = 0; i < 1000 && g.status() == GameStatus::Running; ++i) {
        g.hardDrop();
    }
}

} // namespace

// ---------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------

TEST_CASE("GameState: initial state before start", "[gamestate][lifecycle]")
{
    GameState g;

    REQUIRE(g.status() == GameStatus::NotStarted);
    REQUIRE(g.score() == 0);
    REQUIRE(g.level() == 0);
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE_FALSE(g.activeTetromino().has_value());
    REQUIRE_FALSE(g.nextTetromino().has_value());
    REQUIRE(g.board().rows() == 20);
    REQUIRE(g.board().cols() == 10);
    REQUIRE(countFilled(g.board()) == 0);
    REQUIRE(g.gravityIntervalMs() == 800);
}

TEST_CASE("GameState: custom size and starting level", "[gamestate][lifecycle]")
{
    GameState g{15, 8, 3};

    REQUIRE(g.board().rows() == 15);
    REQUIRE(g.board().cols() == 8);
    REQUIRE(g.level() == 3);
    REQUIRE(g.gravityIntervalMs() == 590);
}

TEST_CASE("GameState: invalid board size throws", "[gamestate][edge]")
{
    REQUIRE_THROWS_AS(GameState(0, 10), std::invalid_argument);
    REQUIRE_THROWS_AS(GameState(20, 0), std::invalid_argument);
}

// Regression test for a fixed bug (tag [bug]).
// Board used to build its vectors with rows * cols BEFORE checking the sizes.
// A negative size turned into a huge size_t, so std::vector threw
// std::length_error instead of std::invalid_argument.
TEST_CASE("GameState: negative board size throws invalid_argument", "[bug][gamestate]")
{
    REQUIRE_THROWS_AS(GameState(-1, 10), std::invalid_argument);
}

TEST_CASE("GameState: actions before start do nothing", "[gamestate][lifecycle][edge]")
{
    GameState g;

    REQUIRE_FALSE(g.tick());
    g.moveLeft();
    g.moveRight();
    g.softDrop();
    g.hardDrop();
    g.rotateClockwise();
    g.rotateCounterClockwise();
    g.pause();
    g.resume();

    REQUIRE(g.status() == GameStatus::NotStarted);
    REQUIRE(g.score() == 0);
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE_FALSE(g.activeTetromino().has_value());
    REQUIRE(countFilled(g.board()) == 0);
}

// ---------------------------------------------------------------------------
// start / pause / resume / reset
// ---------------------------------------------------------------------------

TEST_CASE("GameState: start spawns the active and next pieces", "[gamestate][lifecycle]")
{
    GameState g;
    g.start();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.activeTetromino().has_value());
    REQUIRE(g.nextTetromino().has_value());

    const Tetromino& active = *g.activeTetromino();
    REQUIRE(active.rotation() == Rotation::R0);
    REQUIRE(active.origin().row == 0);
    REQUIRE(active.origin().col == g.board().cols() / 2);
    REQUIRE(g.board().canPlace(active));
}

TEST_CASE("GameState: start keeps the starting level", "[gamestate][lifecycle]")
{
    GameState g{20, 10, 4};
    g.start();

    REQUIRE(g.level() == 4);
    REQUIRE(g.gravityIntervalMs() == 520);
}

TEST_CASE("GameState: start while running does nothing", "[gamestate][lifecycle][edge]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.softDrop();

    const Tetromino before = *g.activeTetromino();
    const auto scoreBefore = g.score();

    g.start();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.score() == scoreBefore);
    REQUIRE(samePosition(*g.activeTetromino(), before));
}

TEST_CASE("GameState: pause and resume", "[gamestate][lifecycle]")
{
    GameState g;
    g.start();

    g.pause();
    REQUIRE(g.status() == GameStatus::Paused);

    SECTION("pausing twice stays paused")
    {
        g.pause();
        REQUIRE(g.status() == GameStatus::Paused);
    }

    SECTION("resume goes back to running")
    {
        g.resume();
        REQUIRE(g.status() == GameStatus::Running);
    }
}

TEST_CASE("GameState: resume when not paused does nothing", "[gamestate][lifecycle][edge]")
{
    GameState g;

    g.resume();
    REQUIRE(g.status() == GameStatus::NotStarted);

    g.start();
    g.resume();
    REQUIRE(g.status() == GameStatus::Running);
}

TEST_CASE("GameState: actions are ignored while paused", "[gamestate][lifecycle]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.softDrop(); // move away from the top so rotation would be possible

    const Tetromino before = *g.activeTetromino();
    const auto scoreBefore = g.score();

    g.pause();

    REQUIRE_FALSE(g.tick());
    g.moveLeft();
    g.moveRight();
    g.softDrop();
    g.hardDrop();
    g.rotateClockwise();
    g.rotateCounterClockwise();

    REQUIRE(g.status() == GameStatus::Paused);
    REQUIRE(g.score() == scoreBefore);
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE(countFilled(g.board()) == 0);
    REQUIRE(samePosition(*g.activeTetromino(), before));
}

TEST_CASE("GameState: reset goes back to the initial state", "[gamestate][lifecycle]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.hardDrop();
    REQUIRE(g.score() > 0);
    REQUIRE(g.lockedPieces() == 1);

    g.reset();

    REQUIRE(g.status() == GameStatus::NotStarted);
    REQUIRE(g.score() == 0);
    REQUIRE(g.level() == 0);
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE_FALSE(g.activeTetromino().has_value());
    REQUIRE_FALSE(g.nextTetromino().has_value());
    REQUIRE(countFilled(g.board()) == 0);

    // The game can be started again after a reset
    g.start();
    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.activeTetromino().has_value());
}

// ---------------------------------------------------------------------------
// Movement and rotation
// ---------------------------------------------------------------------------

TEST_CASE("GameState: moveLeft and moveRight shift the piece by one column", "[gamestate][movement]")
{
    GameState g;
    g.start();
    const int col = g.activeTetromino()->origin().col;

    g.moveLeft();
    REQUIRE(g.activeTetromino()->origin().col == col - 1);

    g.moveRight();
    g.moveRight();
    REQUIRE(g.activeTetromino()->origin().col == col + 1);
}

TEST_CASE("GameState: the piece cannot leave the board sideways", "[gamestate][movement][edge]")
{
    GameState g;
    g.start();

    for (int i = 0; i < 20; ++i) g.moveLeft();
    REQUIRE(minCol(*g.activeTetromino()) == 0);

    for (int i = 0; i < 20; ++i) g.moveRight();
    REQUIRE(maxCol(*g.activeTetromino()) == g.board().cols() - 1);
}

TEST_CASE("GameState: rotation changes the rotation state", "[gamestate][rotation]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.softDrop(); // away from the top wall, so every piece can rotate

    const Rotation r0 = g.activeTetromino()->rotation();

    SECTION("clockwise once")
    {
        g.rotateClockwise();
        REQUIRE(g.activeTetromino()->rotation() == nextRotation(r0));
    }

    SECTION("clockwise four times is a full turn")
    {
        for (int i = 0; i < 4; ++i) g.rotateClockwise();
        REQUIRE(g.activeTetromino()->rotation() == r0);
    }

    SECTION("clockwise then counter-clockwise cancels out")
    {
        g.rotateClockwise();
        g.rotateCounterClockwise();
        REQUIRE(g.activeTetromino()->rotation() == r0);
    }

    SECTION("counter-clockwise once equals clockwise three times")
    {
        g.rotateCounterClockwise();
        Rotation expected = r0;
        for (int i = 0; i < 3; ++i) expected = nextRotation(expected);
        REQUIRE(g.activeTetromino()->rotation() == expected);
    }
}

TEST_CASE("GameState: rotation does not move the piece origin", "[gamestate][rotation]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.softDrop();

    const Position before = g.activeTetromino()->origin();
    g.rotateClockwise();
    const Position after = g.activeTetromino()->origin();

    REQUIRE(after.row == before.row);
    REQUIRE(after.col == before.col);
}

// ---------------------------------------------------------------------------
// Gravity (tick), soft drop and hard drop
// ---------------------------------------------------------------------------

TEST_CASE("GameState: tick moves the piece down without points", "[gamestate][gravity]")
{
    GameState g;
    g.start();
    const int row = g.activeTetromino()->origin().row;

    REQUIRE(g.tick());
    REQUIRE(g.activeTetromino()->origin().row == row + 1);
    REQUIRE(g.score() == 0);
}

TEST_CASE("GameState: tick locks the piece at the bottom and spawns the next one", "[gamestate][gravity]")
{
    GameState g;
    g.start();
    const TetrominoType nextType = g.nextTetromino()->type();

    int ticks = 0;
    while (g.tick()) {
        ++ticks;
        REQUIRE(ticks < g.board().rows()); // safety: must reach the bottom
    }

    REQUIRE(ticks > 0);
    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.lockedPieces() == 1);
    REQUIRE(countFilled(g.board()) == Tetromino::BlockCount);
    REQUIRE(g.score() == 0); // gravity gives no points

    // The "next" piece became the active one, back at the spawn point
    REQUIRE(g.activeTetromino()->type() == nextType);
    REQUIRE(g.activeTetromino()->origin().row == 0);
}

TEST_CASE("GameState: soft drop moves down and gives 1 point per cell", "[gamestate][drop]")
{
    GameState g;
    g.start();
    const int row = g.activeTetromino()->origin().row;

    g.softDrop();
    g.softDrop();
    g.softDrop();

    REQUIRE(g.activeTetromino()->origin().row == row + 3);
    REQUIRE(g.score() == 3);
}

TEST_CASE("GameState: soft drop at the bottom gives no points and does not lock", "[gamestate][drop][edge]")
{
    GameState g;
    g.start();

    for (int i = 0; i < 40; ++i) g.softDrop();

    const auto score = g.score();
    const Tetromino before = *g.activeTetromino();

    g.softDrop();

    REQUIRE(g.score() == score);
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE(samePosition(*g.activeTetromino(), before));
    // Only real moves were counted: one point per row moved
    REQUIRE(score == static_cast<std::uint64_t>(before.origin().row));
}

TEST_CASE("GameState: hard drop locks the piece where it lands", "[gamestate][drop]")
{
    GameState g;
    g.start();

    // Work out where the piece should land, using only the Board API
    Tetromino landing = *g.activeTetromino();
    int expectedCells = 0;
    for (;;) {
        Tetromino down = landing;
        down.setOrigin({landing.origin().row + 1, landing.origin().col});
        if (!g.board().canPlace(down)) break;
        landing = down;
        ++expectedCells;
    }
    const TetrominoType nextType = g.nextTetromino()->type();

    g.hardDrop();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.lockedPieces() == 1);
    REQUIRE(g.score() == static_cast<std::uint64_t>(2 * expectedCells));

    REQUIRE(countFilled(g.board()) == Tetromino::BlockCount);
    for (const auto& p : landing.blocks()) {
        REQUIRE(g.board().cell(p.row, p.col) == CellState::Filled);
        REQUIRE(g.board().cellType(p.row, p.col) == landing.type());
    }

    REQUIRE(g.activeTetromino()->type() == nextType);
}

TEST_CASE("GameState: soft drop points add to hard drop points", "[gamestate][drop]")
{
    GameState g;
    g.start();

    g.softDrop();
    g.softDrop();           // +2, piece is now 2 rows lower
    const int rowAfterSoft = g.activeTetromino()->origin().row;

    // Count remaining cells to the floor
    Tetromino landing = *g.activeTetromino();
    int remaining = 0;
    for (;;) {
        Tetromino down = landing;
        down.setOrigin({landing.origin().row + 1, landing.origin().col});
        if (!g.board().canPlace(down)) break;
        landing = down;
        ++remaining;
    }

    g.hardDrop();

    REQUIRE(rowAfterSoft == 2);
    REQUIRE(g.score() == static_cast<std::uint64_t>(2 + 2 * remaining));
}

TEST_CASE("GameState: locked pieces counter grows with each lock", "[gamestate][drop]")
{
    GameState g;
    g.start();

    g.hardDrop();
    g.moveLeft();
    g.moveLeft();
    g.moveLeft();
    g.hardDrop();
    for (int i = 0; i < 5; ++i) g.moveRight();
    g.hardDrop();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.lockedPieces() == 3);
}

// ---------------------------------------------------------------------------
// Game over
// ---------------------------------------------------------------------------

TEST_CASE("GameState: stacking pieces in the middle ends the game", "[gamestate][gameover]")
{
    GameState g;
    g.start();

    playUntilGameOver(g);

    REQUIRE(g.status() == GameStatus::GameOver);
    REQUIRE_FALSE(g.activeTetromino().has_value());
    REQUIRE(g.lockedPieces() > 0);
    REQUIRE(g.lockedPieces() <= static_cast<std::uint64_t>(20 * 10 / 4));
}

TEST_CASE("GameState: actions are ignored after game over", "[gamestate][gameover][edge]")
{
    GameState g;
    g.start();
    playUntilGameOver(g);
    REQUIRE(g.status() == GameStatus::GameOver);

    const auto score = g.score();
    const auto locked = g.lockedPieces();
    const int filled = countFilled(g.board());

    REQUIRE_FALSE(g.tick());
    g.moveLeft();
    g.moveRight();
    g.softDrop();
    g.hardDrop();
    g.rotateClockwise();
    g.rotateCounterClockwise();
    g.pause();
    g.resume();

    REQUIRE(g.status() == GameStatus::GameOver);
    REQUIRE(g.score() == score);
    REQUIRE(g.lockedPieces() == locked);
    REQUIRE(countFilled(g.board()) == filled);
}

TEST_CASE("GameState: start after game over begins a fresh game", "[gamestate][gameover][lifecycle]")
{
    GameState g;
    g.start();
    playUntilGameOver(g);
    REQUIRE(g.status() == GameStatus::GameOver);

    g.start();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.score() == 0);
    REQUIRE(countFilled(g.board()) == 0);
    REQUIRE(g.activeTetromino().has_value());
}

TEST_CASE("GameState: board too small for any piece is game over at start", "[gamestate][gameover][edge]")
{
    GameState g{1, 1};
    g.start();

    REQUIRE(g.status() == GameStatus::GameOver);
    REQUIRE_FALSE(g.activeTetromino().has_value());
    REQUIRE_FALSE(g.tick());
}

TEST_CASE("GameState: game over when a piece is locked in the top row", "[gamestate][gameover][edge]")
{
    // With only 2 rows almost every piece spawns touching the floor and
    // locks in row 0. (A flat I piece can drop to row 1 first, so the
    // second piece then hits it.) Either way it ends in 1 or 2 pieces.
    GameState g{2, 10};
    g.start();
    REQUIRE(g.status() == GameStatus::Running);

    playUntilGameOver(g);

    REQUIRE(g.status() == GameStatus::GameOver);
    REQUIRE(g.lockedPieces() >= 1);
    REQUIRE(g.lockedPieces() <= 2);
}

// ---------------------------------------------------------------------------
// Design decisions (AJ, 2026-12-12). Run only these with:
//   tetris_tests "[design]"
//
//  - Losing (game over) or reset() restarts the level at the STARTING
//    level (the one given to the constructor, later chosen in the menu).
//  - lockedPieces() is zeroed together with the level.
//  - While paused: resume() continues, reset() restarts; start() does nothing.
// ---------------------------------------------------------------------------

TEST_CASE("Design: start while paused does not restart the game", "[design][gamestate][lifecycle]")
{
    GameState g;
    g.start();
    g.softDrop();
    g.hardDrop();           // one piece locked on the board, score > 0
    g.softDrop();

    const Tetromino before = *g.activeTetromino();
    const auto score = g.score();
    const int filled = countFilled(g.board());

    g.pause();
    g.start();

    REQUIRE(g.status() == GameStatus::Paused);
    REQUIRE(g.score() == score);
    REQUIRE(g.lockedPieces() == 1);
    REQUIRE(countFilled(g.board()) == filled);
    REQUIRE(samePosition(*g.activeTetromino(), before));

    // resume continues exactly where it stopped
    g.resume();
    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(samePosition(*g.activeTetromino(), before));
}

TEST_CASE("Design: reset while paused restarts score, level and locked pieces", "[design][gamestate][lifecycle]")
{
    GameState g{20, 10, 3};
    g.start();
    g.hardDrop();
    g.pause();

    g.reset();

    REQUIRE(g.status() == GameStatus::NotStarted);
    REQUIRE(g.score() == 0);
    REQUIRE(g.level() == 3);         // back to the starting level, not 0
    REQUIRE(g.lockedPieces() == 0);
    REQUIRE(countFilled(g.board()) == 0);

    g.start();
    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.level() == 3);
    REQUIRE(g.lockedPieces() == 0);
}

TEST_CASE("Design: a new game after game over restarts level and locked pieces", "[design][gamestate][gameover]")
{
    GameState g{20, 10, 3};
    g.start();
    playUntilGameOver(g);
    REQUIRE(g.status() == GameStatus::GameOver);
    REQUIRE(g.lockedPieces() > 0);

    g.start();

    REQUIRE(g.status() == GameStatus::Running);
    REQUIRE(g.score() == 0);
    REQUIRE(g.level() == 3);         // the starting level
    REQUIRE(g.lockedPieces() == 0);
}
