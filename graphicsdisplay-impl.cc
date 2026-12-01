module graphicsdisplay;
// implements the graphical display and only redraws changed information

import <string>;
import <optional>;
import block;
import types;
import boardview;
import gameview;
import xwindow;
using namespace std;

// dimensions and positions used throughout the display
namespace {
  constexpr int cellSize = 24;
  constexpr int boardTop = 95;
  constexpr int boardWidth = 11 * cellSize;
  constexpr int boardHeight = 18 * cellSize;

  // returns the starting x coordinate of each player's board
  int boardX(int player) {
    return player == 0 ? 30 : 356;
  }
  // converts a block character into its display colour
  int getColour(char symbol) {
    switch (symbol) {
      case 'I': return Xwindow::Cyan;
      case 'J': return Xwindow::Blue;
      case 'L': return Xwindow::Orange;
      case 'O': return Xwindow::Yellow;
      case 'S': return Xwindow::Green;
      case 'Z': return Xwindow::Red;
      case 'T': return Xwindow::Magenta;
      case '*': return Xwindow::Brown;
      default: return Xwindow::White;
    }
  }
  // converts a blocktype into its corresponding character
  char getSymbol(BlockType type) {
    switch (type) {
      case BlockType::I: return 'I';
      case BlockType::J: return 'J';
      case BlockType::L: return 'L';
      case BlockType::O: return 'O';
      case BlockType::S: return 'S';
      case BlockType::Z: return 'Z';
      case BlockType::T: return 'T';
    }
    return ' ';
  }

  // draws the permanent grid lines of one board
  void drawGrid(Xwindow &window, int x) {
    // vertical lines
    for (int col = 0; col <= 11; col++) {
      window.fillRectangle(
          x + col * cellSize,
          boardTop,
          1,
          boardHeight + 1,
          Xwindow::Black);
    }
    // horizontal lines
    for (int row = 0; row <= 18; row++) {
      window.fillRectangle(
          x,
          boardTop + row * cellSize,
          boardWidth + 1,
          1,
          Xwindow::Black);
    }
  }

  // draws the inside of one cell without covering the grid lines
  void drawCell(Xwindow &window, int x, int y, char symbol) {
    window.fillRectangle(
        x + 1,
        y + 1,
        cellSize - 1,
        cellSize - 1,
        getColour(symbol));
    // blind cells hide the actual block and show a question mark
    if (symbol == '?') {
      window.drawString(x + 9, y + 16, "?");
    }
  }

  // redraws a player's level and score
  void drawStats(Xwindow &window, int x, int level, int score) {
    // remove the old text before drawing the new values
    window.fillRectangle(x, 70, boardWidth, 20, Xwindow::White);
    window.drawString(
        x,
        85,
        "Level: " + to_string(level) +
        "   Score: " + to_string(score));
  }
  // draws the next block using its original block coordinates
  void drawNextBlock(
      Xwindow &window,
      int x,
      const optional<BlockType> &type) {
    const int previewY = 565;
    // erase the previous block preview
    window.fillRectangle(
        x, previewY,
        4 * cellSize + 1,
        2 * cellSize + 1,
        Xwindow::White);
    // there may not be a next block yet
    if (!type.has_value()) {
      return;
    }
    Block preview = Block::create(type.value(), 0);
    const auto &positions = preview.getCoordinates();
    // find the top left corner of the block
    int minRow = positions[0].row;
    int minCol = positions[0].col;
    for (const auto &p : positions) {
      if (p.row < minRow) {
        minRow = p.row;
      }
      if (p.col < minCol) {
        minCol = p.col;
      }
    }
    char symbol = getSymbol(type.value());

    // convert the original block coordinates into preview coordinates
    for (const auto &p : positions) {
      int cellX = x + (p.col - minCol) * cellSize;
      int cellY = previewY + (p.row - minRow) * cellSize;

      // black background creates a border around the preview cell
      window.fillRectangle(
          cellX, cellY,
          cellSize, cellSize,
          Xwindow::Black);
      window.fillRectangle(
          cellX + 1, cellY + 1,
          cellSize - 2, cellSize - 2,
          getColour(symbol));
    }
  }

  // displays the current turn or game status
  void drawStatus(Xwindow &window, const GameView &v) {
    window.fillRectangle(30, 617, 590, 30, Xwindow::White);
    string status;

    if (v.gameOver) {
      status = "Game Over";
    } else if (v.awaitingSpecialAction) {
      status = "Player " + to_string(v.activePlayer + 1) +
               ": Choose a special action";
    } else {
      status = "Player " + to_string(v.activePlayer + 1) +
               "'s turn";
    }
    window.drawString(240, 635, status);
  }
}

// creates the window and draws information that never changes
GraphicsDisplay::GraphicsDisplay() : window{650, 650} {
  window.drawString(290, 25, "BIQUADRIS");

  for (int player = 0; player < 2; player++) {
    int x = boardX(player);
    window.drawString(
        x, 65, "Player " + to_string(player + 1));
    drawGrid(window, x);
    window.drawString(x, 550, "Next:");
  }
}

// updates only the parts of the display that have changed
void GraphicsDisplay::update(const GameView &v) {
  bool firstUpdate = !previousView.has_value();
  for (int player = 0; player < 2; player++) {
    int x = boardX(player);
    // redraw cells that have changed since the previous update
    for (int row = 0; row < 18; row++) {
      for (int col = 0; col < 11; col++) {
        char symbol = v.boards[player][row][col];
        if (firstUpdate) {
          // empty cells are already white when the window is created
          if (symbol != ' ') {
            drawCell(
                window,
                x + col * cellSize,
                boardTop + row * cellSize,
                symbol);
          }
        } else if (
            symbol != previousView->boards[player][row][col]) {
          drawCell(
              window,
              x + col * cellSize,
              boardTop + row * cellSize,
              symbol);
        }
      }
    }
    // redraw the player's level and score only when they change
    if (firstUpdate ||
        v.levels[player] != previousView->levels[player] ||
        v.scores[player] != previousView->scores[player]) {
      drawStats(
          window,
          x,
          v.levels[player],
          v.scores[player]);
    }
    // redraw the next block only when its type changes
    if (firstUpdate ||
        v.nextBlocks[player] != previousView->nextBlocks[player]) {
      drawNextBlock(window, x, v.nextBlocks[player]);
    }
  }
  // update the high score only when necessary
  if (firstUpdate || v.highScore != previousView->highScore) {
    window.fillRectangle(230, 30, 220, 22, Xwindow::White);
    window.drawString(
        270, 45, "High Score: " + to_string(v.highScore));
  }
  // update the status when the turn or game state changes
  if (firstUpdate ||
      v.activePlayer != previousView->activePlayer ||
      v.gameOver != previousView->gameOver ||
      v.awaitingSpecialAction != previousView->awaitingSpecialAction) {
    drawStatus(window, v);
  }
  // save this state so the next update can compare against it
  previousView = v;
}
