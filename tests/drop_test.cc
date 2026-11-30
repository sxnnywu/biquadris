
// tests dropping, locking, collisions with settled blocks,
// row clearing, shifting rows and tracking completed blocks

import <iostream>;
import <array>;
import <vector>;
import types;
import cell;
import block;
import board;

using namespace std;

// creates a block at a given column and drops it
// vertical is used when we need a vertical I block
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

// checks how many occupied cells are on the board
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

// checks how many completed blocks were generated at a given level
int countLevel(const DropResult &result, int level) {
  int count = 0;

  for (int l : result.completedBlockLevels) {
    if (l == level) {
      count++;
    }
  }

  return count;
}

// checks that no rows or completed blocks were cleared
bool noClear(const DropResult &result) {
  return result.rowsCleared == 0 && result.completedBlockLevels.empty();
}

// checks that a failed move or rotation doesnt change coordinates
bool sameCoordinates(const Block &a, const Block &b) {
  for (int i = 0; i < 4; i++) {
    if (a.getCoordinates()[i].row != b.getCoordinates()[i].row ||
        a.getCoordinates()[i].col != b.getCoordinates()[i].col) {
      return false;
    }
  }

  return true;
}

// checks that a block is stored using the correct character and ID
bool checkDropType(BlockType type, char symbol) {
  Board board;

  DropResult result = dropAt(board, type, 0, 2);

  if (!noClear(result) || countOccupied(board) != 4) {
    return false;
  }

  int id = -1;
  int bottomRow = -1;

  for (int row = 0; row < 18; row++) {
    for (int col = 0; col < 11; col++) {
      const Cell &cell = board.getCells()[row][col];

      if (cell.type == ' ') {
        if (cell.blockId != -1) {
          return false;
        }
        continue;
      }

      if (cell.type != symbol || cell.blockId <= 0) {
        return false;
      }

      if (id == -1) {
        id = cell.blockId;
      }

      // all 4 cells should have the same ID
      if (cell.blockId != id) {
        return false;
      }

      if (row > bottomRow) {
        bottomRow = row;
      }
    }
  }

  // on an empty board, the bottom of the block should reach row 17
  return bottomRow == 17;
}

// checks that a second block lands on top of the first one
// and that each placed block gets a different ID
bool checkStacking() {
  Board board;

  if (!noClear(dropAt(board, BlockType::I, 0, 0))) {
    return false;
  }

  int firstId = board.getCells()[17][0].blockId;

  if (!noClear(dropAt(board, BlockType::I, 0, 1))) {
    return false;
  }

  int secondId = board.getCells()[16][0].blockId;

  if (firstId <= 0 || secondId <= 0 || firstId == secondId) {
    return false;
  }

  for (int col = 0; col < 4; col++) {
    if (board.getCells()[17][col].type != 'I' ||
        board.getCells()[17][col].blockId != firstId ||
        board.getCells()[16][col].type != 'I' ||
        board.getCells()[16][col].blockId != secondId) {
      return false;
    }
  }

  return countOccupied(board) == 8;
}

// checks collisions with blocks that have already been dropped
bool checkOccupiedCollisions() {
  Board board;
  dropAt(board, BlockType::I, 0, 0);

  Block b = Block::create(BlockType::I, 0);

  // move to row 16, directly above the settled block
  for (int i = 0; i < 13; i++) {
    if (!board.tryMove(b, Motion::Down)) {
      return false;
    }
  }

  Block original = b;

  // moving down would overlap the settled block
  if (board.tryMove(b, Motion::Down) || !sameCoordinates(b, original)) {
    return false;
  }

  // directly translate a copy into the occupied row
  Block overlapping = b;
  overlapping.translate(Motion::Down);

  if (board.fits(overlapping)) {
    return false;
  }

  // move another block beside the settled block
  Block side = Block::create(BlockType::I, 0);

  for (int i = 0; i < 4; i++) {
    if (!board.tryMove(side, Motion::Right)) {
      return false;
    }
  }

  for (int i = 0; i < 14; i++) {
    if (!board.tryMove(side, Motion::Down)) {
      return false;
    }
  }

  original = side;

  // moving left would collide with the settled block
  if (board.tryMove(side, Motion::Left) || !sameCoordinates(side, original)) {
    return false;
  }

  // the settled board should still only contain the first block
  return countOccupied(board) == 4;
}

// checks that rotations into settled blocks are rejected
bool checkRotationCollision() {
  Board board;

  // place a vertical I block in column 4
  dropAt(board, BlockType::I, 4, 0, true);

  Block b = Block::create(BlockType::I, 0);

  if (!board.tryRotate(b, Rotation::Clockwise)) {
    return false;
  }

  // move the active vertical I block beside it
  for (int i = 0; i < 3; i++) {
    if (!board.tryMove(b, Motion::Right)) {
      return false;
    }
  }

  for (int i = 0; i < 14; i++) {
    if (!board.tryMove(b, Motion::Down)) {
      return false;
    }
  }

  Block original = b;

  // rotating horizontally would overlap column 4
  if (board.tryRotate(b, Rotation::Clockwise) ||
      !sameCoordinates(b, original)) {
    return false;
  }

  if (board.tryRotate(b, Rotation::Counterclockwise) ||
      !sameCoordinates(b, original)) {
    return false;
  }

  return countOccupied(board) == 4;
}

// checks that a block already at the bottom can still be dropped
bool checkAlreadyAtBottom() {
  Board board;
  Block b = Block::create(BlockType::I, 0);

  for (int i = 0; i < 14; i++) {
    if (!board.tryMove(b, Motion::Down)) {
      return false;
    }
  }

  // moving down alone shouldnt lock the block
  if (countOccupied(board) != 0) {
    return false;
  }

  DropResult result = board.drop(b);

  return noClear(result) && countOccupied(board) == 4;
}

// checks that dropping an invalid block doesnt modify the board
bool checkInvalidDrop() {
  Board board;
  Block b = Block::create(BlockType::I, 0);

  b.translate(Motion::Left);

  DropResult result = board.drop(b);

  return noClear(result) && countOccupied(board) == 0;
}

// fills the bottom row using 2 I blocks and a J block
// the J block should only be partially cleared
bool checkSingleRow() {
  Board board;

  if (!noClear(dropAt(board, BlockType::I, 0, 1))) {
    return false;
  }

  if (!noClear(dropAt(board, BlockType::I, 4, 2))) {
    return false;
  }

  DropResult result = dropAt(board, BlockType::J, 8, 3);

  // 1 row and the 2 I blocks should be completely cleared
  if (result.rowsCleared != 1 || result.completedBlockLevels.size() != 2 ||
      countLevel(result, 1) != 1 || countLevel(result, 2) != 1 ||
      countLevel(result, 3) != 0) {
    return false;
  }

  // the top cell of the J block should shift down to row 17
  if (countOccupied(board) != 1 || board.getCells()[17][8].type != 'J' ||
      board.getCells()[17][8].blockId <= 0) {
    return false;
  }

  return true;
}

// checks consecutive row clearing and tracking a partially cleared block
bool checkMultipleRows() {
  Board board;

  // fill columns 0 through 9 of the bottom 2 rows
  for (int col = 0; col < 10; col += 2) {
    if (!noClear(dropAt(board, BlockType::O, col, 1))) {
      return false;
    }
  }

  // a vertical I in column 10 completes both rows
  DropResult first = dropAt(board, BlockType::I, 10, 4, true);

  if (first.rowsCleared != 2 || first.completedBlockLevels.size() != 5 ||
      countLevel(first, 1) != 5 || countLevel(first, 4) != 0) {
    return false;
  }

  // the 2 remaining cells of the I block should shift down
  if (countOccupied(board) != 2 || board.getCells()[16][10].type != 'I' ||
      board.getCells()[17][10].type != 'I') {
    return false;
  }

  int id = board.getCells()[16][10].blockId;

  if (id <= 0 || board.getCells()[17][10].blockId != id) {
    return false;
  }

  // fill the bottom 2 rows again using 5 more O blocks
  for (int col = 0; col < 8; col += 2) {
    if (!noClear(dropAt(board, BlockType::O, col, 2))) {
      return false;
    }
  }

  // the final O block should finish both rows
  DropResult second = dropAt(board, BlockType::O, 8, 2);

  // 5 O blocks and the original partially cleared I block
  // should now be completely removed
  if (second.rowsCleared != 2 || second.completedBlockLevels.size() != 6 ||
      countLevel(second, 2) != 5 || countLevel(second, 4) != 1) {
    return false;
  }

  // the board should be completely empty again
  for (const auto &row : board.getCells()) {
    for (const auto &cell : row) {
      if (cell.type != ' ' || cell.blockId != -1) {
        return false;
      }
    }
  }

  return true;
}

int main() {
  // test all 7 block types
  if (!checkDropType(BlockType::I, 'I') || !checkDropType(BlockType::J, 'J') ||
      !checkDropType(BlockType::L, 'L') || !checkDropType(BlockType::O, 'O') ||
      !checkDropType(BlockType::S, 'S') || !checkDropType(BlockType::Z, 'Z') ||
      !checkDropType(BlockType::T, 'T')) {
    cout << "FAIL: Dropping and locking all 7 blocks." << endl;
    return 1;
  }

  cout << "PASS: Dropping and locking all 7 blocks." << endl;

  if (!checkStacking()) {
    cout << "FAIL: Block stacking and unique IDs." << endl;
    return 1;
  }

  cout << "PASS: Block stacking and unique IDs." << endl;

  if (!checkOccupiedCollisions()) {
    cout << "FAIL: Occupied-cell collisions." << endl;
    return 1;
  }

  cout << "PASS: Occupied-cell collisions." << endl;

  if (!checkRotationCollision()) {
    cout << "FAIL: Rotation collision." << endl;
    return 1;
  }

  cout << "PASS: Rotation collision." << endl;

  if (!checkAlreadyAtBottom()) {
    cout << "FAIL: Dropping a block already at the bottom." << endl;
    return 1;
  }

  cout << "PASS: Dropping a block already at the bottom." << endl;

  if (!checkInvalidDrop()) {
    cout << "FAIL: Invalid drop." << endl;
    return 1;
  }

  cout << "PASS: Invalid drop." << endl;

  if (!checkSingleRow()) {
    cout << "FAIL: Single row clearing." << endl;
    return 1;
  }

  cout << "PASS: Single row clearing and partial block tracking." << endl;

  if (!checkMultipleRows()) {
    cout << "FAIL: Multiple row clearing." << endl;
    return 1;
  }

  cout << "PASS: Multiple row clearing." << endl;
  cout << "PASS: Completed block tracking and generation levels." << endl;

  cout << "All drop tests passed." << endl;

  return 0;
}
