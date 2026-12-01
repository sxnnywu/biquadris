export module gameview;
// stores all the information needed by both displays

import <array>;
import <optional>;
import boardview;
import types;

using namespace std;

export struct GameView {
  array<BoardView, 2> boards{};
  array<int, 2> levels{};
  array<int, 2> scores{};
  array<optional<BlockType>, 2> nextBlocks{};

  int highScore = 0;
  int activePlayer = 0;
  bool gameOver = false;
  bool awaitingSpecialAction = false;

  // initialize both boards with empty cells
  GameView() {
    for (auto &board : boards) {
      for (auto &row : board) {
        row.fill(' ');
      }
    }
  }
};
