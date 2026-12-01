export module board;
// defines the board class, which stores the playing area
// and declares functions for movements, detecting collisions,
// rotations, placements, clearing rows

import <array>;
import <map>;
import cell;
import blockrecord;
import block;
import types;
using namespace std;

export class Board {
  // array of 18 rows, each row with 11 Cells
  array<array<Cell, 11>, 18> cells{};
  // creates empty map, then each placed Block's ID will
  // be associated with its blockrecord
  map<int, BlockRecord> records;
  // when block is placed, its assigned this ID
  // which will be incremented so a new block gets a unique ID
  int nextBlockId = 1;
  // clears full rows and tracks removed blocks
  DropResult clearRows();

 public:
  // checks if a block can occupy a position
  bool fits(const Block &b) const;
  // other classes use this to view board and not modify it, used for display
  // not in the UML, since its an accessor
  const array<array<Cell, 11>, 18> &getCells() const;
  // moves a temporary copy of the block so an invalid move
  // doesn't affect the original block and
  // updates the original and returns true if the move is valid
  bool tryMove(Block &b, Motion m);
  // same logic as tryMove, but rotates the temporary copy instead
  bool tryRotate(Block &b, Rotation r);
  // drops the block and locks it onto the board and clears full rows
  DropResult drop(Block b);
  // drops the 1x1 star block in the centre column and clears full rows
  DropResult dropStar(int level);
};
