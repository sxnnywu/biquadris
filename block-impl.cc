module block;
// implements block class

using namespace std;

// creates a block at its starting position on the board
Block Block::create(BlockType t, int level) {
  Block b{};
  b.type = t;
  b.generationLevel = level;

  if (t == BlockType::I) {
    b.coordinates = {Position{3, 0}, Position{3, 1}, Position{3, 2},
                     Position{3, 3}};
  } else if (t == BlockType::J) {
    b.coordinates = {Position{2, 0}, Position{3, 0}, Position{3, 1},
                     Position{3, 2}};
  } else if (t == BlockType::L) {
    b.coordinates = {Position{2, 2}, Position{3, 0}, Position{3, 1},
                     Position{3, 2}};
  } else if (t == BlockType::O) {
    b.coordinates = {Position{2, 0}, Position{2, 1}, Position{3, 0},
                     Position{3, 1}};
  } else if (t == BlockType::S) {
    b.coordinates = {Position{2, 1}, Position{2, 2}, Position{3, 0},
                     Position{3, 1}};
  } else if (t == BlockType::Z) {
    b.coordinates = {Position{2, 0}, Position{2, 1}, Position{3, 1},
                     Position{3, 2}};
  } else if (t == BlockType::T) {
    b.coordinates = {Position{2, 0}, Position{2, 1}, Position{2, 2},
                     Position{3, 1}};
  }

  return b;
}

// returns the block's type
BlockType Block::getType() const { return type; }

// returns the coordinates
const array<Position, 4> &Block::getCoordinates() const { return coordinates; }

// returns the level the block was originally generated at
int Block::getGenerationLevel() const { return generationLevel; }

// moves all four cells of a block
// in the specified direction
// tryMove() checks if a movement is valid
void Block::translate(Motion m) {
  for (auto &p : coordinates) {
    if (m == Motion::Left) {
      p.col--;
    } else if (m == Motion::Right) {
      p.col++;
    } else if (m == Motion::Down) {
      p.row++;
    }
  }
}

// rotates the block while keeping the bottom left corner
// of its bounding rectangle in the same position
void Block::rotate(Rotation r) {
  // start with the first cell's coordinates
  int minRow = coordinates[0].row;
  int maxRow = coordinates[0].row;
  int minCol = coordinates[0].col;
  int maxCol = coordinates[0].col;

  // find the smallest rectangle containing the block
  for (const auto &p : coordinates) {
    if (p.row < minRow) {
      minRow = p.row;
    }
    if (p.row > maxRow) {
      maxRow = p.row;
    }
    if (p.col < minCol) {
      minCol = p.col;
    }
    if (p.col > maxCol) {
      maxCol = p.col;
    }
  }
  int width = maxCol - minCol + 1;
  int height = maxRow - minRow + 1;
  // rotate each cell relative to the bottom left corner
  for (auto &p : coordinates) {
    int x = p.col - minCol;
    int y = maxRow - p.row;
    int newX;
    int newY;

    if (r == Rotation::Clockwise) {
      newX = y;
      newY = width - 1 - x;
    } else {
      newX = height - 1 - y;
      newY = x;
    }
    // convert back to the actual board coordinates
    p.col = minCol + newX;
    p.row = maxRow - newY;
  }
}
