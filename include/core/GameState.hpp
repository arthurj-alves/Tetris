#pragma once

#include "Board.hpp"
#include "Tetromino.hpp"
#include "TetrominoFactory.hpp"
#include "ScoreManager.hpp"
#include "LevelManager.hpp"
#include <optional>

namespace tetris::core {

enum class GameStatus {
    NotStarted,
    Running,
    Paused,
    GameOver
};

class GameState {
public:
    GameState(int rows = 20, int cols = 10, int startingLevel = 0);

    const Board& board() const noexcept { return board_; }
    const std::optional<Tetromino>& activeTetromino() const noexcept { return activeTetromino_; }
    const std::optional<Tetromino>& nextTetromino() const noexcept { return nextTetromino_; }

    std::uint64_t score() const noexcept { return scoreManager_.score(); }
    int level() const noexcept { return levelManager_.level(); }
    GameStatus status() const noexcept { return status_; }

    // Control API for the controller / input layer
    // start(): begins a new game at the starting level. Does nothing while
    // Running or Paused (use resume() to continue, reset() to restart).
    void start();
    void pause();
    void resume();
    void reset();

    // One gravity step (called periodically according to LevelManager)
    // Returns true if piece moved down; false if it locked or could not move
    bool tick();

    // Player actions
    void moveLeft();
    void moveRight();
    void softDrop();  // move down one, if possible
    void hardDrop();  // drop to the bottom and lock

    void rotateClockwise();
    void rotateCounterClockwise();

    int gravityIntervalMs() const noexcept;

    // number of times a piece has been locked in the current game
    // (zeroed by start() and reset(), together with the level).
    std::uint64_t lockedPieces() const noexcept { return lockedPieces_; }
private:
    Board board_;
    TetrominoFactory factory_;
    ScoreManager scoreManager_;
    LevelManager levelManager_;

    std::optional<Tetromino> activeTetromino_;
    std::optional<Tetromino> nextTetromino_;

    GameStatus status_{GameStatus::NotStarted};

    // Level a new game starts at (after reset() or after a game over).
    int startingLevel_;

    // monotonic counter of locked tetrominoes.
    std::uint64_t lockedPieces_{0};

    bool spawnNewTetromino();
    void lockActiveTetrominoAndProcessLines();

    // Helper to try move active tetromino by dx, dy
    bool tryMove(int dRow, int dCol);
    bool tryRotate(bool clockwise);
};

} // namespace tetris::core
