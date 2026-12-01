module heavy;

import block;
import board;
import types;

// after motion
bool Heavy::afterMotion(Board &board, Block &block, Motion motion) {

  // only apply special heaviness after left or right movement
  if (motion == Motion::Down) {
    return true;
  }
  // attempt to move down twice
  return board.tryMove(block, Motion::Down) && board.tryMove(block, Motion::Down);
}
