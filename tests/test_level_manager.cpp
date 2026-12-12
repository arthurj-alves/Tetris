#include <catch2/catch_test_macros.hpp>

#include "core/LevelManager.hpp"

using namespace tetris::core;

TEST_CASE("LevelManager: default starts at level 0 with no lines", "[levelmanager]")
{
    LevelManager lm;

    REQUIRE(lm.level() == 0);
    REQUIRE(lm.totalLinesCleared() == 0);
}

TEST_CASE("LevelManager: custom starting level", "[levelmanager]")
{
    LevelManager lm{7};

    REQUIRE(lm.level() == 7);
    REQUIRE(lm.totalLinesCleared() == 0);
}

TEST_CASE("LevelManager: level goes up every 10 lines", "[levelmanager][progression]")
{
    LevelManager lm;

    SECTION("9 lines is not enough")
    {
        lm.onLinesCleared(4);
        lm.onLinesCleared(4);
        lm.onLinesCleared(1);
        REQUIRE(lm.totalLinesCleared() == 9);
        REQUIRE(lm.level() == 0);
    }

    SECTION("exactly 10 lines reaches level 1")
    {
        lm.onLinesCleared(4);
        lm.onLinesCleared(4);
        lm.onLinesCleared(2);
        REQUIRE(lm.totalLinesCleared() == 10);
        REQUIRE(lm.level() == 1);
    }

    SECTION("lines above the threshold count toward the next level")
    {
        lm.onLinesCleared(4);
        lm.onLinesCleared(4);
        lm.onLinesCleared(4); // 12
        REQUIRE(lm.level() == 1);

        lm.onLinesCleared(4);
        lm.onLinesCleared(4); // 20
        REQUIRE(lm.level() == 2);
    }

    SECTION("many lines one at a time")
    {
        for (int i = 0; i < 100; ++i) {
            lm.onLinesCleared(1);
            REQUIRE(lm.level() == (i + 1) / 10);
        }
        REQUIRE(lm.totalLinesCleared() == 100);
        REQUIRE(lm.level() == 10);
    }
}

TEST_CASE("LevelManager: zero or negative lines are ignored", "[levelmanager][edge]")
{
    LevelManager lm;

    lm.onLinesCleared(0);
    lm.onLinesCleared(-5);

    REQUIRE(lm.totalLinesCleared() == 0);
    REQUIRE(lm.level() == 0);
}

// Current rule: level = max(current level, totalLines / 10).
// So with a starting level of 5, the level only goes up after 60 lines.
TEST_CASE("LevelManager: starting level is kept until lines catch up", "[levelmanager][progression]")
{
    LevelManager lm{5};

    for (int i = 0; i < 59; ++i) {
        lm.onLinesCleared(1);
    }
    REQUIRE(lm.level() == 5);

    lm.onLinesCleared(1); // 60 lines
    REQUIRE(lm.level() == 6);
}

TEST_CASE("LevelManager: level never goes down", "[levelmanager][progression]")
{
    LevelManager lm{3};

    lm.onLinesCleared(4);
    REQUIRE(lm.level() == 3);
}

TEST_CASE("LevelManager: reset clears lines and sets the level", "[levelmanager]")
{
    LevelManager lm;

    for (int i = 0; i < 6; ++i) {
        lm.onLinesCleared(4); // 24 lines
    }
    REQUIRE(lm.level() == 2);

    SECTION("reset with no argument goes back to level 0")
    {
        lm.reset();
        REQUIRE(lm.level() == 0);
        REQUIRE(lm.totalLinesCleared() == 0);
    }

    SECTION("reset with a starting level")
    {
        lm.reset(4);
        REQUIRE(lm.level() == 4);
        REQUIRE(lm.totalLinesCleared() == 0);
    }
}

TEST_CASE("LevelManager: gravity interval gets faster with level", "[levelmanager][gravity]")
{
    // 800 ms at level 0, minus 70 ms per level
    REQUIRE(LevelManager{0}.gravityIntervalMs() == 800);
    REQUIRE(LevelManager{1}.gravityIntervalMs() == 730);
    REQUIRE(LevelManager{5}.gravityIntervalMs() == 450);
    REQUIRE(LevelManager{10}.gravityIntervalMs() == 100);
}

TEST_CASE("LevelManager: gravity interval never goes below 50 ms", "[levelmanager][gravity][edge]")
{
    REQUIRE(LevelManager{11}.gravityIntervalMs() == 50);  // 800 - 770 = 30 -> 50
    REQUIRE(LevelManager{12}.gravityIntervalMs() == 50);
    REQUIRE(LevelManager{100}.gravityIntervalMs() == 50);
}

TEST_CASE("LevelManager: gravity interval follows level changes", "[levelmanager][gravity]")
{
    LevelManager lm;
    REQUIRE(lm.gravityIntervalMs() == 800);

    lm.onLinesCleared(4);
    lm.onLinesCleared(4);
    lm.onLinesCleared(2); // level 1
    REQUIRE(lm.gravityIntervalMs() == 730);

    lm.reset();
    REQUIRE(lm.gravityIntervalMs() == 800);
}
