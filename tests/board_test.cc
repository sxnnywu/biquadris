
// tests board dimensions, empty cells, starting positions,
// boundaries, movement and rotation of blocks

import <iostream>;
import <array>;
import cell;
import types;
import block;
import board;

using namespace std;

// checks if two blocks occupy the same positions
// order of the coordinates doesn't matter
bool samePositions(const Block &a, const Block &b) {
  for (const auto &p : a.getCoordinates()) {
    bool found = false;

    for (const auto &q : b.getCoordinates()) {
      if (p.row == q.row && p.col == q.col) {
        found = true;
      }
    }

    if (!found) {
      return false;
    }
  }

  return true;
}

// checks if the block contains a specific coordinate
bool hasPosition(const Block &b, int row, int col) {
  for (const auto &p : b.getCoordinates()) {
    if (p.row == row && p.col == col) {
      return true;
    }
  }

  return false;
}

// tests valid and invalid movement
bool checkMovement() {
  Board board;
  Block b = Block::create(BlockType::O, 2);
  Block original = b;

  // cant move left from the starting position
  if (board.tryMove(b, Motion::Left) || !samePositions(b, original)) {
    return false;
  }

  // move right
  if (!board.tryMove(b, Motion::Right)) {
    return false;
  }

  for (int i = 0; i < 4; i++) {
    if (b.getCoordinates()[i].row != original.getCoordinates()[i].row ||
        b.getCoordinates()[i].col != original.getCoordinates()[i].col + 1) {
      return false;
    }
  }

  // move left back to the starting position
  if (!board.tryMove(b, Motion::Left) || !samePositions(b, original)) {
    return false;
  }

  // move down
  if (!board.tryMove(b, Motion::Down)) {
    return false;
  }

  for (int i = 0; i < 4; i++) {
    if (b.getCoordinates()[i].row != original.getCoordinates()[i].row + 1 ||
        b.getCoordinates()[i].col != original.getCoordinates()[i].col) {
      return false;
    }
  }

  // move an I block to the right edge
  Block right = Block::create(BlockType::I, 0);

  for (int i = 0; i < 7; i++) {
    if (!board.tryMove(right, Motion::Right)) {
      return false;
    }
  }

  Block rightEdge = right;

  // cant move any further right
  if (board.tryMove(right, Motion::Right) || !samePositions(right, rightEdge)) {
    return false;
  }

  // move an I block to the bottom edge
  Block bottom = Block::create(BlockType::I, 0);

  for (int i = 0; i < 14; i++) {
    if (!board.tryMove(bottom, Motion::Down)) {
      return false;
    }
  }

  Block bottomEdge = bottom;

  // cant move any further down
  if (board.tryMove(bottom, Motion::Down) ||
      !samePositions(bottom, bottomEdge)) {
    return false;
  }

  // movement shouldnt change the block type or level
  return b.getType() == BlockType::O && b.getGenerationLevel() == 2;
}

// checks the exact clockwise and counterclockwise J shapes
bool checkRotationDirections() {
  Board board;
  Block clockwise = Block::create(BlockType::J, 2);

  if (!board.tryRotate(clockwise, Rotation::Clockwise)) {
    return false;
  }

  // expected clockwise J shape from the specification
  if (!hasPosition(clockwise, 1, 0) || !hasPosition(clockwise, 1, 1) ||
      !hasPosition(clockwise, 2, 0) || !hasPosition(clockwise, 3, 0)) {
    return false;
  }

  Block counterclockwise = Block::create(BlockType::J, 2);

  if (!board.tryRotate(counterclockwise, Rotation::Counterclockwise)) {
    return false;
  }

  // expected counterclockwise J shape
  if (!hasPosition(counterclockwise, 1, 1) ||
      !hasPosition(counterclockwise, 2, 1) ||
      !hasPosition(counterclockwise, 3, 0) ||
      !hasPosition(counterclockwise, 3, 1)) {
    return false;
  }

  return clockwise.getType() == BlockType::J &&
         clockwise.getGenerationLevel() == 2 &&
         counterclockwise.getType() == BlockType::J &&
         counterclockwise.getGenerationLevel() == 2;
}

// checks that rotations can be reversed
// and that 4 rotations bring the block back to its original shape
bool checkRotationCycle(BlockType type) {
  Board board;
  Block original = Block::create(type, 2);
  Block b = original;

  for (int i = 0; i < 4; i++) {
    if (!board.tryRotate(b, Rotation::Clockwise)) {
      return false;
    }
  }

  if (!samePositions(b, original)) {
    return false;
  }

  for (int i = 0; i < 4; i++) {
    if (!board.tryRotate(b, Rotation::Counterclockwise)) {
      return false;
    }
  }

  if (!samePositions(b, original)) {
    return false;
  }

  // clockwise followed by counterclockwise should cancel out
  if (!board.tryRotate(b, Rotation::Clockwise) ||
      !board.tryRotate(b, Rotation::Counterclockwise)) {
    return false;
  }

  return samePositions(b, original) && b.getType() == type &&
         b.getGenerationLevel() == 2;
}

// checks if a vertical I block can use all 3 reserve rows
bool checkReserveRows() {
  Board board;
  Block b = Block::create(BlockType::I, 0);

  if (!board.tryRotate(b, Rotation::Clockwise)) {
    return false;
  }

  for (int row = 0; row < 4; row++) {
    if (!hasPosition(b, row, 0)) {
      return false;
    }
  }

  return board.fits(b);
}

// checks if an invalid rotation leaves the original block alone
bool checkBlockedRotation() {
  Board board;
  Block b = Block::create(BlockType::I, 0);

  // rotate it vertically first
  if (!board.tryRotate(b, Rotation::Clockwise)) {
    return false;
  }

  // move the vertical block to column 10
  for (int i = 0; i < 10; i++) {
    if (!board.tryMove(b, Motion::Right)) {
      return false;
    }
  }

  Block original = b;

  // rotating horizontally would go outside the board
  if (board.tryRotate(b, Rotation::Clockwise) || !samePositions(b, original)) {
    return false;
  }

  if (board.tryRotate(b, Rotation::Counterclockwise) ||
      !samePositions(b, original)) {
    return false;
  }

  return true;
}

// checks rotation after moving away from the starting position
bool checkRotationAnchor() {
  Board board;
  Block b = Block::create(BlockType::J, 0);

  // move right 4 times and down 3 times
  for (int i = 0; i < 4; i++) {
    if (!board.tryMove(b, Motion::Right)) {
      return false;
    }
  }

  for (int i = 0; i < 3; i++) {
    if (!board.tryMove(b, Motion::Down)) {
      return false;
    }
  }

  if (!board.tryRotate(b, Rotation::Clockwise)) {
    return false;
  }

  // the bottom left corner should still be at row 6, col 4
  return hasPosition(b, 4, 4) && hasPosition(b, 4, 5) && hasPosition(b, 5, 4) &&
         hasPosition(b, 6, 4);
}

int main() {
  Board b;
  const auto &cells = b.getCells();

  // check the number of rows
  if (cells.size() != 18) {
    cout << "FAIL: Incorrect number of rows." << endl;
    return 1;
  }

  cout << "PASS: Board has 18 rows." << endl;

  // check the number of columns in each row
  for (const auto &row : cells) {
    if (row.size() != 11) {
      cout << "FAIL: Incorrect number of columns." << endl;
      return 1;
    }
  }

  cout << "PASS: All rows have 11 columns." << endl;

  // check that every cell starts off empty
  for (const auto &row : cells) {
    for (const auto &cell : row) {
      if (cell.type != ' ' || cell.blockId != -1) {
        cout << "FAIL: Cell is not initialized correctly." << endl;
        return 1;
      }
    }
  }

  cout << "PASS: All cells are empty." << endl;

  // check that all 7 blocks fit at their starting positions
  if (!b.fits(Block::create(BlockType::I, 0)) ||
      !b.fits(Block::create(BlockType::J, 0)) ||
      !b.fits(Block::create(BlockType::L, 0)) ||
      !b.fits(Block::create(BlockType::O, 0)) ||
      !b.fits(Block::create(BlockType::S, 0)) ||
      !b.fits(Block::create(BlockType::Z, 0)) ||
      !b.fits(Block::create(BlockType::T, 0))) {
    cout << "FAIL: A block doesn't fit at its starting position." << endl;
    return 1;
  }

  cout << "PASS: All 7 blocks fit at their starting positions." << endl;

  // move a block outside the left side of the board
  Block left = Block::create(BlockType::I, 0);
  left.translate(Motion::Left);

  if (b.fits(left)) {
    cout << "FAIL: Block fits outside left boundary." << endl;
    return 1;
  }

  cout << "PASS: Left boundary detected." << endl;

  // move an I block to the right edge of the board
  Block right = Block::create(BlockType::I, 0);

  for (int i = 0; i < 7; i++) {
    right.translate(Motion::Right);
  }

  if (!b.fits(right)) {
    cout << "FAIL: Block doesn't fit at right edge." << endl;
    return 1;
  }

  cout << "PASS: Block fits at right edge." << endl;

  right.translate(Motion::Right);

  if (b.fits(right)) {
    cout << "FAIL: Block fits outside right boundary." << endl;
    return 1;
  }

  cout << "PASS: Right boundary detected." << endl;

  // move an I block from row 3 to row 17
  Block bottom = Block::create(BlockType::I, 0);

  for (int i = 0; i < 14; i++) {
    bottom.translate(Motion::Down);
  }

  if (!b.fits(bottom)) {
    cout << "FAIL: Block doesn't fit at bottom edge." << endl;
    return 1;
  }

  cout << "PASS: Block fits at bottom edge." << endl;

  bottom.translate(Motion::Down);

  if (b.fits(bottom)) {
    cout << "FAIL: Block fits outside bottom boundary." << endl;
    return 1;
  }

  cout << "PASS: Bottom boundary detected." << endl;

  // test movement
  if (!checkMovement()) {
    cout << "FAIL: Valid or invalid movement." << endl;
    return 1;
  }

  cout << "PASS: Valid and invalid movement." << endl;

  // test both rotation directions
  if (!checkRotationDirections()) {
    cout << "FAIL: Rotation directions." << endl;
    return 1;
  }

  cout << "PASS: Clockwise and counterclockwise rotation." << endl;

  // test rotation cycles for all 7 shapes
  if (!checkRotationCycle(BlockType::I) || !checkRotationCycle(BlockType::J) ||
      !checkRotationCycle(BlockType::L) || !checkRotationCycle(BlockType::O) ||
      !checkRotationCycle(BlockType::S) || !checkRotationCycle(BlockType::Z) ||
      !checkRotationCycle(BlockType::T)) {
    cout << "FAIL: Rotation cycles." << endl;
    return 1;
  }

  cout << "PASS: Rotation cycles for all 7 blocks." << endl;

  // test rotations using the reserve rows
  if (!checkReserveRows()) {
    cout << "FAIL: Reserve row rotation." << endl;
    return 1;
  }

  cout << "PASS: Reserve row rotation." << endl;

  // test invalid rotations at the right boundary
  if (!checkBlockedRotation()) {
    cout << "FAIL: Blocked rotation." << endl;
    return 1;
  }

  cout << "PASS: Blocked rotation." << endl;

  // test rotation after moving the block
  if (!checkRotationAnchor()) {
    cout << "FAIL: Rotation anchor." << endl;
    return 1;
  }

  cout << "PASS: Rotation anchor preserved." << endl;

  cout << "All board tests passed." << endl;

  return 0;
}
