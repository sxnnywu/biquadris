export module types;
// shared data types used across classes

import <vector>;
// row and column of the cell on the board
export struct Position {
  int row;
  int col;
};

// all 7 possible shapes
export enum class BlockType { I, J, L, O, S, Z, T };

// you cant move up in this game, so these are the directions
export enum class Motion { Left, Right, Down };

// the 2 directions a block can rotate
export enum class Rotation { Clockwise, Counterclockwise };

// information returned after dropping a block
// used by player to calculate the score
// uses vector because we don't know how many blocks 
// will be removed after a drop, vecs can grow as needed
export struct DropResult {
  int rowsCleared = 0;
  std::vector<int> completedBlockLevels;
};
