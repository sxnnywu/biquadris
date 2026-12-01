module player;

import <string>;
import block;
import level;
import types;

// constructor
Player::Player(const std::string &level0Filename)
    : level{Level::create(0)} {

  // load level 0 block sequence from supplied file
  level0Sequence.load(level0Filename);
}

// generate next block
Block Player::generateBlock() {
  return level->generate(level0Sequence.next());
}

// set up this player's current + preview blocks
bool Player::beginGame() {
  const Block startingBlock = generateBlock();

  // check if starting block fits on board
  if (!board.fits(startingBlock)) {
    currentBlock.reset();
    nextBlock.reset();
    return false;
  }

  const Block previewBlock = generateBlock();
  currentBlock = startingBlock;
  nextBlock = previewBlock;
  return true;
}

// move
bool Player::move(Motion motion, int count) {

  // check if block exists
  if (!currentBlock) {
    return false;
  }

  // move up to [count] times, stop if blocked
  int moved = 0;
  while (moved < count && board.tryMove(*currentBlock, motion)) {
    ++moved;
  }
  return moved > 0;
}

// rotate
bool Player::rotate(Rotation rotation, int count) {

  // check if block exists
  if (!currentBlock) {
    return false;
  }

  // rotate up to [count] times, stop if blocked
  int rotated = 0;
  while (rotated < count && board.tryRotate(*currentBlock, rotation)) {
    ++rotated;
  }
  return rotated > 0;
}

// drop
DropResult Player::drop() {

  // check if block exists
  if (!currentBlock) {
    return DropResult{};
  }

  // drop block + reset current block
  DropResult result = board.drop(*currentBlock);
  currentBlock.reset();
  return result;
}
