#include <catch2/catch_test_macros.hpp>

#include "core/ScoreManager.hpp"

using namespace tetris::core;

// Line-clear scoring per level is covered in test_scoring_and_lines.cpp.
// This file covers drop points, accumulation, reset and invalid inputs.

TEST_CASE("ScoreManager: starts at zero", "[scoremanager]")
{
    ScoreManager s;
    REQUIRE(s.score() == 0);
}

TEST_CASE("ScoreManager: soft drop gives 1 point per cell", "[scoremanager][drop]")
{
    ScoreManager s;

    s.addSoftDropCells(1);
    REQUIRE(s.score() == 1);

    s.addSoftDropCells(5);
    REQUIRE(s.score() == 6);
}

TEST_CASE("ScoreManager: hard drop gives 2 points per cell", "[scoremanager][drop]")
{
    ScoreManager s;

    s.addHardDropCells(1);
    REQUIRE(s.score() == 2);

    s.addHardDropCells(18);
    REQUIRE(s.score() == 38);
}

TEST_CASE("ScoreManager: zero or negative drop cells are ignored", "[scoremanager][drop][edge]")
{
    ScoreManager s;

    s.addSoftDropCells(0);
    s.addSoftDropCells(-3);
    s.addHardDropCells(0);
    s.addHardDropCells(-7);

    REQUIRE(s.score() == 0);
}

TEST_CASE("ScoreManager: negative line count is ignored", "[scoremanager][lines][edge]")
{
    ScoreManager s;

    s.addLinesCleared(-1, 0);
    s.addLinesCleared(-4, 3);

    REQUIRE(s.score() == 0);
}

TEST_CASE("ScoreManager: every invalid line count above 4 is ignored", "[scoremanager][lines][edge]")
{
    ScoreManager s;

    for (int lines = 5; lines <= 20; ++lines) {
        s.addLinesCleared(lines, 0);
    }

    REQUIRE(s.score() == 0);
}

TEST_CASE("ScoreManager: points accumulate across different sources", "[scoremanager]")
{
    ScoreManager s;

    s.addSoftDropCells(3);       // +3
    s.addHardDropCells(10);      // +20
    s.addLinesCleared(1, 0);     // +40
    s.addLinesCleared(4, 2);     // +1200 * 3 = 3600

    REQUIRE(s.score() == 3 + 20 + 40 + 3600);
}

TEST_CASE("ScoreManager: high levels multiply line points", "[scoremanager][lines]")
{
    ScoreManager s;

    s.addLinesCleared(4, 29); // 1200 * 30
    REQUIRE(s.score() == 36000);
}

TEST_CASE("ScoreManager: reset sets score back to zero", "[scoremanager]")
{
    ScoreManager s;

    s.addLinesCleared(4, 9);
    s.addHardDropCells(5);
    REQUIRE(s.score() > 0);

    s.reset();
    REQUIRE(s.score() == 0);

    // Still works normally after a reset
    s.addSoftDropCells(2);
    REQUIRE(s.score() == 2);
}

// ---------------------------------------------------------------------------
// Regression test for a fixed bug (tag [bug]).
// A negative level made (level + 1) <= 0. The negative product was then cast
// to uint64_t and the score wrapped around to a huge number.
// ---------------------------------------------------------------------------
TEST_CASE("ScoreManager: negative level must not wrap the score", "[bug][scoremanager]")
{
    ScoreManager s;

    s.addLinesCleared(1, -2); // (−2 + 1) * 40 = −40
    REQUIRE(s.score() < 1000);
}
