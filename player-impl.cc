module player;

import <cstddef>;
import <memory>;
import <optional>;
import <string>;
import <utility>;
import block;
import boardview;
import level;
import levelfactory;
import specialeffect;
import types;

// creates a player and loads the level 0 block sequence
Player::Player(const std::string &level0Filename)
    : level{LevelFactory::create(0)} {
  level0Sequence.load(level0Filename);
}

// generates the next block based on the player's current level and settings
Block Player::generateBlock() {
  const int currentLevel = level->getNumber();

  // level 0 uses the block sequence loaded when the player was created
  if (currentLevel == 0) {
    return level->generate(level0Sequence.next());
  }

  // levels 3 and 4 use the override sequence when random generation is disabled
  if (currentLevel >= 3 && !randomEnabled) {
    return level->generate(overrideSequence.next());
  }

  // all other cases use the level's normal random block generation
  return level->generate(std::nullopt);
}

// places a block as the current block if it fits on the board
bool Player::spawn(Block startingBlock) {
  // the player loses if the new block cannot fit
  if (!board.fits(startingBlock)) {
    lose();
    return false;
  }

  // generate the preview block after confirming the starting block fits
  const Block previewBlock = generateBlock();
  currentBlock = startingBlock;
  nextBlock = previewBlock;
  lost = false;
  return true;
}

// clears the current and preview blocks and marks the player as having lost
void Player::lose() {
  currentBlock.reset();
  nextBlock.reset();
  lost = true;
}

// starts the game by generating and spawning the first block
bool Player::beginGame() {
  return spawn(generateBlock());
}

// applies the automatic downward movement required at levels 3 and 4
bool Player::applyLevelHeaviness(Block &block) {
  return block.getGenerationLevel() >= 3 && board.tryMove(block, Motion::Down);
}

// applies any active special effects after a movement
// returns false when an effect requires the block to be dropped
bool Player::applyMotionEffects(Block &block, Motion motion) {
  for (const auto &effect : effects) {
    if (!effect->afterMotion(board, block, motion)) {
      return false;
    }
  }
  return true;
}

// moves the current block and handles any drop caused by a special effect
bool Player::move(Motion motion, int count) {
  std::optional<DropResult> forcedDrop;
  return move(motion, count, forcedDrop);
}

// moves the current block and stores the result if an effect forces a drop
bool Player::move(Motion motion, int count, std::optional<DropResult> &forcedDrop) {
  // clear any result left over from a previous movement
  forcedDrop.reset();

  // movement requires an active block and a positive number of attempts
  if (!currentBlock || count <= 0) {
    return false;
  }

  // repeat the requested movement until the count is reached or the block is blocked
  int moved = 0;
  while (moved < count && board.tryMove(*currentBlock, motion)) {
    ++moved;
  }

  // apply level heaviness and then check whether special effects force a drop
  const bool fell = applyLevelHeaviness(*currentBlock);
  if (moved > 0 && !applyMotionEffects(*currentBlock, motion)) {
    forcedDrop = drop();
  }

  return moved > 0 || fell;
}

// rotates the current block as many times as possible
bool Player::rotate(Rotation rotation, int count) {
  // rotation requires an active block and a positive number of attempts
  if (!currentBlock || count <= 0) {
    return false;
  }

  // repeat the rotation until the count is reached or the rotation is blocked
  int rotated = 0;
  while (rotated < count && board.tryRotate(*currentBlock, rotation)) {
    ++rotated;
    // four successful quarter-turns return the block to its starting position
    if (rotated == 4) {
      rotated += ((count - rotated) / 4) * 4;
    }
  }

  const bool fell = applyLevelHeaviness(*currentBlock);
  return rotated > 0 || fell;
}

// locks the current block onto the board and calculates the resulting score
DropResult Player::drop() {
  if (!currentBlock) {
    return DropResult{};
  }

  // place the current block and clear any active effects
  DropResult result = board.drop(*currentBlock);
  effects.clear();

  // when no rows are cleared, update the consecutive blocks-since-clear count
  // and check whether the current level has an additional after-drop effect
  if (result.rowsCleared == 0) {
    ++blocksSinceClear;

    const DropResult levelResult = level->afterDrop(board, blocksSinceClear);

    // include any extra rows and completed block levels from the level effect
    result.rowsCleared += levelResult.rowsCleared;
    result.completedBlockLevels.insert(result.completedBlockLevels.end(),
                                       levelResult.completedBlockLevels.begin(),
                                       levelResult.completedBlockLevels.end());
  }

  // reset the streak and award points when one or more rows are cleared
  if (result.rowsCleared > 0) {
    blocksSinceClear = 0;

    // calculate row-clear points using the current level and number of rows cleared
    const int rowClearBase = level->getNumber() + result.rowsCleared;
    score += rowClearBase * rowClearBase;
  }

  // award additional points for each completed block, based on its generation level
  for (int generationLevel : result.completedBlockLevels) {
    const int completedBlockBase = generationLevel + 1;
    score += completedBlockBase * completedBlockBase;
  }

  // remove the block that was just dropped and spawn the preview block
  currentBlock.reset();
  spawn(*nextBlock);
  return result;
}

// changes the player's current level by the requested amount
void Player::changeLevel(int delta) {
  const int currentLevel = level->getNumber();

  // limit the change so the resulting level stays between 0 and 4
  if (delta < -currentLevel) {
    delta = -currentLevel;
  }
  else if (delta > 4 - currentLevel) {
    delta = 4 - currentLevel;
  }

  // create a new level object when the level actually changes
  if (delta != 0) {
    level = LevelFactory::create(currentLevel + delta);
  }
}

// replaces the current block with a new block of the requested type
bool Player::replaceCurrent(BlockType type) {
  if (!currentBlock) {
    return false;
  }

  // create the replacement using the player's current level
  const Block replacement = Block::create(type, level->getNumber());

  // do not replace the current block if the new block cannot fit
  if (!board.fits(replacement)) {
    return false;
  }

  currentBlock = replacement;
  return true;
}

// forces the current block to the requested type, causing a loss if replacement fails
void Player::forceCurrent(BlockType type) {
  if (currentBlock && !replaceCurrent(type)) {
    lose();
  }
}

// loads a specified block sequence for use at levels 3 and 4
void Player::useSequence(const std::string &filename) {
  if (level->getNumber() >= 3) {
    overrideSequence.load(filename);
    randomEnabled = false;
  }
}

// switches back to random block generation at levels 3 and 4
void Player::useRandom() {
  if (level->getNumber() >= 3) {
    randomEnabled = true;
  }
}

// adds a special effect to the player's active effects
void Player::applyEffect(std::unique_ptr<SpecialEffect> effect) {
  if (effect) {
    effects.push_back(std::move(effect));
  }
}

// creates a display-ready copy of the board, including the current block and active effects
BoardView Player::getBoardView() const {
  BoardView view{};
  const auto &cells = board.getCells();

  // copy the contents of the board into the display view
  for (std::size_t row = 0; row < view.size(); ++row) {
    for (std::size_t col = 0; col < view[row].size(); ++col) {
      view[row][col] = cells[row][col].type;
    }
  }

  // draw the current falling block on top of the existing board cells
  if (currentBlock) {
    constexpr char symbols[] = {'I', 'J', 'L', 'O', 'S', 'Z', 'T'};
    const char symbol = symbols[static_cast<int>(currentBlock->getType())];
    for (const auto &position : currentBlock->getCoordinates()) {
      view[position.row][position.col] = symbol;
    }
  }

  // allow active effects to modify what is shown in the display
  for (const auto &effect : effects) {
    effect->mask(view);
  }

  return view;
}

// creates a 4-by-4 preview of the next block
std::array<std::array<char, 4>, 4> Player::getNextBlockView() const {
  std::array<std::array<char, 4>, 4> preview{};

  // initialize the preview as empty
  for (auto &row : preview) {
    row.fill(' ');
  }

  if (nextBlock) {
    constexpr char symbols[] = {'I', 'J', 'L', 'O', 'S', 'Z', 'T'};
    const char symbol = symbols[static_cast<int>(nextBlock->getType())];

    // find the top-left position of the block's coordinates
    int minRow = 18;
    int minCol = 11;
    for (const auto &position : nextBlock->getCoordinates()) {
      if (position.row < minRow) minRow = position.row;
      if (position.col < minCol) minCol = position.col;
    }

    // shift the block coordinates so they fit within the preview grid
    for (const auto &position : nextBlock->getCoordinates()) {
      int row = position.row - minRow;
      int col = position.col - minCol;
      if (row >= 0 && row < 4 && col >= 0 && col < 4) {
        preview[row][col] = symbol;
      }
    }
  }

  return preview;
}

// returns the player's current difficulty level
int Player::getLevel() const {
  return level->getNumber();
}

// returns the player's current score
int Player::getScore() const {
  return score;
}

// reports whether the player has lost
bool Player::hasLost() const {
  return lost;
}

// returns the type of the next block, or an empty optional if none exists
std::optional<BlockType> Player::getNextBlockType() const {
  if (!nextBlock.has_value()) {
    return std::nullopt;
  }
  return nextBlock->getType();
}
