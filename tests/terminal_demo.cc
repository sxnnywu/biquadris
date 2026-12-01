
// interactive demo for testing board and block functionality
// separate from the actual biquadris game

import <iostream>;
import <array>;
import <string>;
import <vector>;
import types;
import cell;
import block;
import board;

using namespace std;

// converts a blocktype into the character used for display
char blockSymbol(BlockType type) {
  if (type == BlockType::I) {
    return 'I';
  } else if (type == BlockType::J) {
    return 'J';
  } else if (type == BlockType::L) {
    return 'L';
  } else if (type == BlockType::O) {
    return 'O';
  } else if (type == BlockType::S) {
    return 'S';
  } else if (type == BlockType::Z) {
    return 'Z';
  }

  return 'T';
}

// checks if the active block occupies this position
bool containsPosition(const Block &b, int row, int col) {
  for (const auto &p : b.getCoordinates()) {
    if (p.row == row && p.col == col) {
      return true;
    }
  }

  return false;
}

// displays the next block using its starting coordinates
void printNext(BlockType type) {
  Block next = Block::create(type, 0);

  cout << "Next:" << endl;

  for (int row = 2; row <= 3; row++) {
    for (int col = 0; col < 4; col++) {
      if (containsPosition(next, row, col)) {
        cout << blockSymbol(type);
      } else {
        cout << ' ';
      }
    }

    cout << endl;
  }
}

// prints settled cells and overlays the active block
// without modifying the actual board
void printBoard(const Board &board, const Block &active, BlockType next,
                int totalRows) {
  const auto &cells = board.getCells();

  cout << endl;
  cout << "BIQUADRIS BOARD DEMO" << endl;
  cout << "Rows cleared: " << totalRows << endl;
  cout << "  01234567890" << endl;
  cout << " +-----------+" << endl;

  // only overlay the active block if it fits
  bool showActive = board.fits(active);

  for (int row = 0; row < 18; row++) {
    cout << " |";

    for (int col = 0; col < 11; col++) {
      if (showActive && containsPosition(active, row, col)) {
        cout << blockSymbol(active.getType());
      } else {
        cout << cells[row][col].type;
      }
    }

    cout << "|" << endl;

    // separates the 3 reserve rows from the rest of the board
    if (row == 2) {
      cout << " +-----------+" << endl;
    }
  }

  cout << " +-----------+" << endl;

  printNext(next);
}

// displays the information returned by a drop
void printDropResult(const DropResult &result) {
  cout << "Rows cleared by this drop: " << result.rowsCleared << endl;

  cout << "Completed block levels: ";

  if (result.completedBlockLevels.empty()) {
    cout << "none";
  } else {
    for (int level : result.completedBlockLevels) {
      cout << level << ' ';
    }
  }

  cout << endl;
}

int main() {
  Board board;

  // fixed sequence makes it easy to test row clearing
  array<BlockType, 8> sequence{BlockType::I, BlockType::I, BlockType::J,
                               BlockType::O, BlockType::T, BlockType::L,
                               BlockType::S, BlockType::Z};

  int currentIndex = 0;
  int nextIndex = 1;
  int totalRows = 0;

  Block active = Block::create(sequence[currentIndex], 0);

  string command;
  bool gameOver = false;

  cout << "Commands:" << endl;
  cout << "left right down clockwise counterclockwise" << endl;
  cout << "drop star restart quit" << endl;

  printBoard(board, active, sequence[nextIndex], totalRows);

  while (true) {
    cout << endl;
    cout << "Enter command: ";

    // stops the demo if input ends
    if (!(cin >> command)) {
      break;
    }

    if (command == "quit") {
      break;
    }

    // reset the board and the sequence
    if (command == "restart") {
      board = Board{};
      currentIndex = 0;
      nextIndex = 1;
      totalRows = 0;
      gameOver = false;

      active = Block::create(sequence[currentIndex], 0);

      cout << "Board restarted." << endl;

    } else if (gameOver) {
      cout << "Game over. Enter restart or quit." << endl;
      continue;

    } else if (command == "left") {
      if (!board.tryMove(active, Motion::Left)) {
        cout << "Move blocked." << endl;
      }

    } else if (command == "right") {
      if (!board.tryMove(active, Motion::Right)) {
        cout << "Move blocked." << endl;
      }

    } else if (command == "down") {
      if (!board.tryMove(active, Motion::Down)) {
        cout << "Move blocked." << endl;
      }

    } else if (command == "clockwise") {
      if (!board.tryRotate(active, Rotation::Clockwise)) {
        cout << "Rotation blocked." << endl;
      }

    } else if (command == "counterclockwise") {
      if (!board.tryRotate(active, Rotation::Counterclockwise)) {
        cout << "Rotation blocked." << endl;
      }

    } else if (command == "drop") {
      DropResult result = board.drop(active);

      totalRows += result.rowsCleared;
      printDropResult(result);

      // the next block becomes the active block
      currentIndex = nextIndex;

      // move to the next block in the sequence
      nextIndex++;

      // return to the beginning when the sequence ends
      if (nextIndex == static_cast<int>(sequence.size())) {
        nextIndex = 0;
      }

      active = Block::create(sequence[currentIndex], 0);

    } else if (command == "star") {
      // manually drop a level 4 star for testing
      if (board.getCells()[0][5].type != ' ') {
        cout << "Star entry blocked." << endl;
      } else {
        DropResult result = board.dropStar(4);

        totalRows += result.rowsCleared;
        printDropResult(result);
      }

    } else {
      cout << "Unknown command." << endl;
      continue;
    }

    // check if there is room for the active block
    if (!board.fits(active)) {
      gameOver = true;
      cout << "GAME OVER: Active block doesnt fit." << endl;
    }

    printBoard(board, active, sequence[nextIndex], totalRows);
  }

  cout << "Demo ended." << endl;

  return 0;
}
