// tests star placement, stacking, unique IDs,
// row clearing and completed star tracking

import <iostream>;
import <array>;
import <vector>;
import cell;
import types;
import block;
import board;

using namespace std;

// counts occupied cells on the board
int countOccupied(const Board &board) {
  int count = 0;

  for (const auto &row : board.getCells()) {
    for (const auto &cell : row) {
      if (cell.type != ' ') {
        count++;
      }
    }
  }

  return count;
}

// counts how many completed blocks were generated at a level
int countLevel(const DropResult &result, int level) {
  int count = 0;

  for (int l : result.completedBlockLevels) {
    if (l == level) {
      count++;
    }
  }

  return count;
}

// checks if no rows or blocks were cleared
bool noClear(const DropResult &result) {
  return result.rowsCleared == 0 && result.completedBlockLevels.empty();
}

// creates and drops a normal block at a given column
DropResult dropAt(Board &board, BlockType type, int col, int level,
                  bool vertical = false) {
  Block b = Block::create(type, level);

  if (vertical) {
    b.rotate(Rotation::Clockwise);
  }

  for (int i = 0; i < col; i++) {
    b.translate(Motion::Right);
  }

  return board.drop(b);
}

// checks that a star lands in the centre of an empty board
bool checkStarPlacement() {
  Board board;

  DropResult result = board.dropStar(4);

  if (!noClear(result)) {
    return false;
  }

  const Cell &star = board.getCells()[17][5];

  return star.type == '*' && star.blockId > 0 && countOccupied(board) == 1;
}

// checks that stars stack on each other
// and have different block IDs
bool checkStarStacking() {
  Board board;

  board.dropStar(4);
  board.dropStar(4);
  board.dropStar(4);

  const auto &cells = board.getCells();

  int firstId = cells[17][5].blockId;
  int secondId = cells[16][5].blockId;
  int thirdId = cells[15][5].blockId;

  if (firstId <= 0 || secondId <= 0 || thirdId <= 0) {
    return false;
  }

  if (firstId == secondId || firstId == thirdId || secondId == thirdId) {
    return false;
  }

  for (int row = 15; row <= 17; row++) {
    if (cells[row][5].type != '*') {
      return false;
    }
  }

  return countOccupied(board) == 3;
}

// checks that a star stops above a normal block
bool checkStarCollision() {
  Board board;

  // this I block occupies columns 4 through 7
  dropAt(board, BlockType::I, 4, 0);

  board.dropStar(4);

  const auto &cells = board.getCells();

  return cells[17][5].type == 'I' && cells[16][5].type == '*' &&
         cells[17][5].blockId != cells[16][5].blockId &&
         countOccupied(board) == 5;
}

// checks that normal blocks also collide with stars
bool checkNormalBlockCollision() {
  Board board;

  board.dropStar(4);

  // this block should stop above the star
  dropAt(board, BlockType::I, 4, 0);

  const auto &cells = board.getCells();

  for (int col = 4; col < 8; col++) {
    if (cells[16][col].type != 'I') {
      return false;
    }
  }

  return cells[17][5].type == '*' && countOccupied(board) == 5;
}

// fills the bottom row except for the centre column
// a star should complete the row
bool checkStarRowClear() {
  Board board;

  // fill columns 0 through 3
  if (!noClear(dropAt(board, BlockType::I, 0, 1))) {
    return false;
  }

  // fill column 4 using a vertical I
  if (!noClear(dropAt(board, BlockType::I, 4, 2, true))) {
    return false;
  }

  // fill columns 6 through 9
  if (!noClear(dropAt(board, BlockType::I, 6, 3))) {
    return false;
  }

  // fill column 10 using a vertical I
  if (!noClear(dropAt(board, BlockType::I, 10, 2, true))) {
    return false;
  }

  // the star should complete the bottom row
  DropResult result = board.dropStar(4);

  // both horizontal I blocks and the star
  // should be completely removed
  if (result.rowsCleared != 1 || result.completedBlockLevels.size() != 3 ||
      countLevel(result, 1) != 1 || countLevel(result, 3) != 1 ||
      countLevel(result, 4) != 1 || countLevel(result, 2) != 0) {
    return false;
  }

  // both vertical I blocks should have 3 cells left
  if (countOccupied(board) != 6) {
    return false;
  }

  const auto &cells = board.getCells();

  for (int row = 15; row <= 17; row++) {
    if (cells[row][4].type != 'I' || cells[row][10].type != 'I') {
      return false;
    }
  }

  // centre column should be empty again
  return cells[17][5].type == ' ' && cells[17][5].blockId == -1;
}

// checks that a blocked star entry doesnt modify the board
bool checkFullCentreColumn() {
  Board board;

  // fill the entire centre column
  for (int i = 0; i < 18; i++) {
    if (!noClear(board.dropStar(4))) {
      return false;
    }
  }

  if (countOccupied(board) != 18) {
    return false;
  }

  int topId = board.getCells()[0][5].blockId;

  // another star has nowhere to go
  DropResult result = board.dropStar(4);

  return noClear(result) && countOccupied(board) == 18 &&
         board.getCells()[0][5].blockId == topId;
}

int main() {
  if (!checkStarPlacement()) {
    cout << "FAIL: Star placement." << endl;
    return 1;
  }

  cout << "PASS: Star placement." << endl;

  if (!checkStarStacking()) {
    cout << "FAIL: Star stacking and unique IDs." << endl;
    return 1;
  }

  cout << "PASS: Star stacking and unique IDs." << endl;

  if (!checkStarCollision()) {
    cout << "FAIL: Star collision with normal block." << endl;
    return 1;
  }

  cout << "PASS: Star collision with normal block." << endl;

  if (!checkNormalBlockCollision()) {
    cout << "FAIL: Normal block collision with star." << endl;
    return 1;
  }

  cout << "PASS: Normal block collision with star." << endl;

  if (!checkStarRowClear()) {
    cout << "FAIL: Star row clearing and tracking." << endl;
    return 1;
  }

  cout << "PASS: Star row clearing and tracking." << endl;

  if (!checkFullCentreColumn()) {
    cout << "FAIL: Full centre column." << endl;
    return 1;
  }

  cout << "PASS: Full centre column." << endl;

  cout << "All star tests passed." << endl;

  return 0;
}
