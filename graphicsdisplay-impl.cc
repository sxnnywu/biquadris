module graphicsdisplay;
// implements the graphical display and only redraws changed information

import <string>;
import gameview;
import xwindow;

using namespace std;

namespace {
constexpr int cellSize = 24;
constexpr int boardTop = 95;
constexpr int boardWidth = 11 * cellSize;
constexpr int boardHeight = 18 * cellSize;

// starting x coordinate of each player's board
int boardX(int player) { return player == 0 ? 30 : 356; }

// converts a block character into its display colour
int getColour(char symbol) {
  switch (symbol) {
    case 'I':
      return Xwindow::Cyan;
    case 'J':
      return Xwindow::Blue;
    case 'L':
      return Xwindow::Orange;
    case 'O':
      return Xwindow::Yellow;
    case 'S':
      return Xwindow::Green;
    case 'Z':
      return Xwindow::Red;
    case 'T':
      return Xwindow::Magenta;
    case '*':
      return Xwindow::Brown;
    default:
      return Xwindow::White;
  }
}

// treats null characters as empty spaces
char normalize(char symbol) { return symbol == '\0' ? ' ' : symbol; }

// draws the permanent grid lines of one board
void drawGrid(Xwindow &window, int x) {
  for (int col = 0; col <= 11; col++) {
    window.fillRectangle(x + col * cellSize, boardTop, 1, boardHeight + 1,
                         Xwindow::Black);
  }

  for (int row = 0; row <= 18; row++) {
    window.fillRectangle(x, boardTop + row * cellSize, boardWidth + 1, 1,
                         Xwindow::Black);
  }
}

// draws one cell without covering the grid lines
void drawCell(Xwindow &window, int x, int y, char symbol) {
  window.fillRectangle(x + 1, y + 1, cellSize - 1, cellSize - 1,
                       getColour(symbol));
  // show a question mark for cells hidden by blind
  if (symbol == '?') {
    window.drawString(x + 9, y + 16, "?");
  }
}

// redraws a player's level and score
void drawStats(Xwindow &window, int x, int level, int score) {
  window.fillRectangle(x, 70, boardWidth, 20, Xwindow::White);
  window.drawString(
      x, 85, "Level: " + to_string(level) + "   Score: " + to_string(score));
}

// draws the next block using the player's 4x4 preview
void drawNextBlock(Xwindow &window, int x, const PlayerView &p) {
  const int previewY = 565;
  // erase the previous block preview
  window.fillRectangle(x, previewY, 4 * cellSize, 4 * cellSize, Xwindow::White);

  // draw each occupied cell in the preview
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      char symbol = normalize(p.nextBlock[row][col]);
      if (symbol == ' ') {
        continue;
      }
      int cellX = x + col * cellSize;
      int cellY = previewY + row * cellSize;
      // draw the border
      window.fillRectangle(cellX, cellY, cellSize, cellSize, Xwindow::Black);
      // fill the inside with the block's colour
      window.fillRectangle(cellX + 1, cellY + 1, cellSize - 2, cellSize - 2,
                           getColour(symbol));
    }
  }
}

// displays whose turn it is or whether the game is over
void drawStatus(Xwindow &window, const GameView &v) {
  window.fillRectangle(30, 665, 590, 30, Xwindow::White);
  string status;
  if (v.gameOver) {
    status = "Game Over";
  } else if (!v.commandError.empty()) {
    window.drawString(30, 685, v.commandError.substr(0, 96));
    return;
  } else {
    status = "Player " + to_string(v.activePlayer + 1) + "'s turn";
  }
  window.drawString(240, 685, status);
}
}  // namespace

// creates the window and draws permanent information
GraphicsDisplay::GraphicsDisplay(bool keyboardEnabled)
    : window{650, 750}, keyboardEnabled{keyboardEnabled} {
  drawFrame();
}

void GraphicsDisplay::drawFrame() {
  window.drawString(290, 25, "BIQUADRIS");
  for (int player = 0; player < 2; player++) {
    int x = boardX(player);
    window.drawString(x, 65, "Player " + to_string(player + 1));
    drawGrid(window, x);
    window.drawString(x, 550, "Next:");
  }
  if (keyboardEnabled) {
    window.drawString(30, 707,
                      "Left/Right/Down: move   Up/X and Z: rotate   Space: drop");
  }
  drawInputPrompt();
}

void GraphicsDisplay::drawInputPrompt() {
  window.fillRectangle(30, 711, 590, 31, Xwindow::White);
  string prompt = inputPrompt;
  if (inputCaret != string::npos) {
    // Keep the cursor visible when a command is wider than the window.
    const string::size_type start = inputCaret > 80 ? inputCaret - 80 : 0;
    prompt = inputPrompt.substr(start, 92);
    prompt.insert(inputCaret - start, 1, '|');
  } else if (prompt.empty()) {
    prompt = keyboardEnabled ? "+/-: change level   /: type a command"
                             : "Type commands in the terminal.";
  }
  window.drawString(30, 733, prompt);
}

void GraphicsDisplay::setInputPrompt(const string &prompt, string::size_type caret) {
  if (prompt != inputPrompt || caret != inputCaret) {
    inputPrompt = prompt;
    inputCaret = caret;
    drawInputPrompt();
  }
}

void GraphicsDisplay::repaint() {
  drawFrame();
  if (previousView) {
    const GameView view = *previousView;
    previousView.reset();
    update(view);
  }
}

int GraphicsDisplay::connectionFd() const { return window.connectionFd(); }

optional<WindowEvent> GraphicsDisplay::nextEvent() { return window.nextEvent(); }

// updates only information that has changed
void GraphicsDisplay::update(const GameView &v) {
  bool firstUpdate = !previousView.has_value();

  for (int player = 0; player < 2; player++) {
    int x = boardX(player);
    const PlayerView &p = v.players[player];
    // redraw changed board cells
    for (int row = 0; row < 18; row++) {
      for (int col = 0; col < 11; col++) {
        char symbol = normalize(p.cells[row][col]);
        if (firstUpdate) {
          // empty cells are already white
          if (symbol != ' ') {
            drawCell(window, x + col * cellSize, boardTop + row * cellSize,
                     symbol);
          }
        } else if (symbol !=
                   normalize(previousView->players[player].cells[row][col])) {
          drawCell(window, x + col * cellSize, boardTop + row * cellSize,
                   symbol);
        }
      }
    }
    // update level and score only when they change
    if (firstUpdate || p.level != previousView->players[player].level ||
        p.score != previousView->players[player].score) {
      drawStats(window, x, p.level, p.score);
    }
    // check whether any of the next block's cells have changed
    bool previewChanged = firstUpdate;

    if (!firstUpdate) {
      for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
          if (normalize(p.nextBlock[row][col]) !=
              normalize(previousView->players[player].nextBlock[row][col])) {
            previewChanged = true;
          }
        }
      }
    }
    // only redraw the preview if it has changed
    if (previewChanged) {
      drawNextBlock(window, x, p);
    }
  }
  // update high score only when necessary
  if (firstUpdate || v.highScore != previousView->highScore) {
    window.fillRectangle(230, 30, 220, 22, Xwindow::White);
    window.drawString(270, 45, "High Score: " + to_string(v.highScore));
  }
  // update the status only when the game state changes
  if (firstUpdate || v.activePlayer != previousView->activePlayer ||
      v.gameOver != previousView->gameOver ||
      v.commandError != previousView->commandError) {
    drawStatus(window, v);
  }
  // save the state for comparison during the next update
  previousView = v;
}
