module board;
// implements Board class
using namespace std;

// other classes use this to view board and not modify it, used for display
const array<array<Cell, 11>, 18> &Board::getCells() const { return cells; }

// checks if all 4 cells of the block fit on the board
bool Board::fits(const Block &b) const {
  for (const auto &p : b.getCoordinates()) {
    // check if the position is outside the board
    if (p.row < 0 || p.row >= 18 || p.col < 0 || p.col >= 11) {
      return false;
    }
    // check if another block already occupies this cell
    if (cells[p.row][p.col].type != ' ') {
      return false;
    }
  }
  // true when all 4 cells are within the board and aren't occupied
  return true;
}

// moves temporary block
bool Board::tryMove(Block &b, Motion m) {
  Block candidate = b;
  candidate.translate(m);
  // if the new position is invalid, leave the original block unchanged
  if (!fits(candidate)) {
    return false;
  }
  // otherwise update the original block
  b = candidate;
  return true;
}

// tries to rotate the block without letting it leave the board
// or collide with another block
bool Board::tryRotate(Block &b, Rotation r) {
  Block candidate = b;
  candidate.rotate(r);
  // if the rotation is invalid, leave the original block alone
  if (!fits(candidate)) {
    return false;
  }
  // otherwise update the original block
  b = candidate;
  return true;
}

// drops the block as far down as it can go
// then locks its cells onto the board and clears full rows
DropResult Board::drop(Block b) {
  // the block should already fit before being dropped
  if (!fits(b)) {
    return DropResult{};
  }
  // keep moving down until the block cant move any further
  while (tryMove(b, Motion::Down)) {
  }
  // give the placed block its own ID
  int id = nextBlockId;
  nextBlockId++;
  // convert the blocktype into a character for the cells
  BlockType type = b.getType();
  char symbol = 'I';
  if (type == BlockType::J) {
    symbol = 'J';
  } else if (type == BlockType::L) {
    symbol = 'L';
  } else if (type == BlockType::O) {
    symbol = 'O';
  } else if (type == BlockType::S) {
    symbol = 'S';
  } else if (type == BlockType::Z) {
    symbol = 'Z';
  } else if (type == BlockType::T) {
    symbol = 'T';
  }
  // keep track of the original level and all 4 cells
  records[id] = BlockRecord{b.getGenerationLevel(), 4};
  // lock each of the 4 cells onto the board
  for (const auto &p : b.getCoordinates()) {
    cells[p.row][p.col].type = symbol;
    cells[p.row][p.col].blockId = id;
  }
  // clear any completed rows and return the results
  return clearRows();
}

// once an entire row has been filled, it disappears, 
// and the blocks above move down by one unit
// clears full rows and shifts the rows above them down
// also keeps track of any blocks that are completely removed
DropResult Board::clearRows() {
  DropResult result;
  // start at the bottom of the board
  int row = 17;
  while (row >= 0) {
    bool full = true;
    // check if every cell in this row is occupied
    for (int col = 0; col < 11; col++) {
      if (cells[row][col].type == ' ') {
        full = false;
        break;
      }
    }
    // if the row isnt full, move on to the row above
    if (!full) {
      row--;
      continue;
    }
    // this row is full
    result.rowsCleared++;
    // update the remaining cell count for each affected block
    for (int col = 0; col < 11; col++) {
      int id = cells[row][col].blockId;
      records[id].remainingCells--;
      // if all cells of this block are gone, save its level
      // and remove its record
      if (records[id].remainingCells == 0) {
        result.completedBlockLevels.push_back(
            records[id].generationLevel);
        records.erase(id);
      }
    }
    // shift all rows above the cleared row down by one
    for (int r = row; r > 0; r--) {
      cells[r] = cells[r - 1];
    }
    // reset the top row to empty cells
    cells[0] = {};
    // dont decrement row here because a new row
    // has shifted into the position we just cleared
  }
  return result;
}

// drops a 1x1 star block into the centre column
// tracks it like a normal block but with only one cell
DropResult Board::dropStar(int level) {
  int col = 5;
  int row = 0;
  // make sure there is room for the star to enter the board
  if (cells[row][col].type != ' ') {
    return DropResult{};
  }
  // move down until the next cell is occupied
  // or the bottom of the board is reached
  while (row < 17 && cells[row + 1][col].type == ' ') {
    row++;
  }
  // assign the star its own unique block ID
  int id = nextBlockId;
  nextBlockId++;
  // the star only has one cell
  records[id] = BlockRecord{level, 1};
  // lock the star onto the board
  cells[row][col].type = '*';
  cells[row][col].blockId = id;
  // stars can also complete rows
  return clearRows();
}
