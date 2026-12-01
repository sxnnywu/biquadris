module level4;

import board;
import types;

// inherit directly from level 3
Level4::Level4() : Level3{4} {}

// after drop
DropResult Level4::afterDrop(Board &board, int blocksSinceClear) {

  // drop a star on the 5th, 10th, 15th, ... consecutive drop without a row clear
  if (blocksSinceClear > 0 && blocksSinceClear % 5 == 0) {
    return board.dropStar(getNumber());
  }
  return {};
}
