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

// constructor
Player::Player(const std::string &level0Filename)
    : level{LevelFactory::create(0)} {
  // load level 0 block sequence from supplied file
  level0Sequence.load(level0Filename);
}

// generate a block using the player's current level
Block Player::generateBlock() {
  const int currentLevel = level->getNumber();

  // level 0
  if (currentLevel == 0) {
    return level->generate(level0Sequence.next());
  }

  // level 3 or higher
  if (currentLevel >= 3 && !randomEnabled) {
    return level->generate(overrideSequence.next());
  }

  // generate a block randomly
  return level->generate(std::nullopt);
}

// make supplied block the current block
bool Player::spawn(Block startingBlock) {
  // check if starting block fits on board (if not, player loses)
  if (!board.fits(startingBlock)) {
    lose();
    return false;
  }

  const Block previewBlock = generateBlock();
  currentBlock = startingBlock;
  nextBlock = previewBlock;
  lost = false;
  return true;
}

void Player::lose() {
  currentBlock.reset();
  nextBlock.reset();
  lost = true;
}

// set up this player's current + preview blocks
bool Player::beginGame() { return spawn(generateBlock()); }

// apply level heaviness for level 3 or 4 blocks
bool Player::applyLevelHeaviness(Block &block) {
  return block.getGenerationLevel() >= 3 && board.tryMove(block, Motion::Down);
}

// apply motion effects
bool Player::applyMotionEffects(Block &block, Motion motion) {
  // loop through effects
  for (const auto &effect : effects) {
    // stop applying effects if one requires a forced drop
    if (!effect->afterMotion(board, block, motion)) {
      return false;
    }
  }
  return true;
}

// move current block + return whether it moved or not
bool Player::move(Motion motion, int count) {
  std::optional<DropResult> forcedDrop;
  return move(motion, count, forcedDrop);
}

// move current block + report any forced drop
bool Player::move(Motion motion, int count,
                  std::optional<DropResult> &forcedDrop) {
  // clear previous move's drop result
  forcedDrop.reset();

  // check if a block exists and the command runs at least once
  if (!currentBlock || count <= 0) {
    return false;
  }

  // move up to [count] times, stop if blocked
  int moved = 0;
  while (moved < count && board.tryMove(*currentBlock, motion)) {
    ++moved;
  }
  const bool fell = applyLevelHeaviness(*currentBlock);
  if (moved > 0 && !applyMotionEffects(*currentBlock, motion)) {
    forcedDrop = drop();
  }
  return moved > 0 || fell;
}

// rotate
bool Player::rotate(Rotation rotation, int count) {
  // check if a block exists and the command runs at least once
  if (!currentBlock || count <= 0) {
    return false;
  }

  // rotate up to count times, stop if blocked
  int rotated = 0;
  while (rotated < count && board.tryRotate(*currentBlock, rotation)) {
    rotated++;

    // skip redundant cycles after four successful rotations
    if (rotated == 4) {
      rotated += ((count - rotated) / 4) * 4;
    }
  }

  const bool fell = applyLevelHeaviness(*currentBlock);
  return rotated > 0 || fell;
}

// drop block
DropResult Player::drop() {
  // check if block exists
  if (!currentBlock) {
    return DropResult{};
  }

  // drop current block
  DropResult result = board.drop(*currentBlock);
  effects.clear();

  // if the piece clears no rows, extend the streak and check
  // this level's after-drop rule
  if (result.rowsCleared == 0) {
    // streak of drops without clearing a row
    ++blocksSinceClear;

    // get any additional clear results from the current level
    const DropResult levelResult = level->afterDrop(board, blocksSinceClear);

    // update rows cleared and completed block levels
    result.rowsCleared += levelResult.rowsCleared;
    result.completedBlockLevels.insert(result.completedBlockLevels.end(),
                                       levelResult.completedBlockLevels.begin(),
                                       levelResult.completedBlockLevels.end());
  }

  // check if any rows have been cleared by the block or the star
  if (result.rowsCleared > 0) {
    blocksSinceClear = 0;

    // add (current level + rows cleared) ^ 2 to score
    const int rowClearBase = level->getNumber() + result.rowsCleared;
    score += rowClearBase * rowClearBase;
  }
  // loop through generation levels of all blocks cleared by this drop
  for (int generationLevel : result.completedBlockLevels) {
    // add (block generation level + 1) ^ 2 to score
    const int completedBlockBase = generationLevel + 1;
    score += completedBlockBase * completedBlockBase;
  }

  // try to spawn preview block
  currentBlock.reset();
  spawn(*nextBlock);
  return result;
}

// change level
void Player::changeLevel(int delta) {
  // get current level
  const int currentLevel = level->getNumber();

  // bound the requested change so new level stays between 0-4
  if (delta < -currentLevel) {
    delta = -currentLevel;
  } else if (delta > 4 - currentLevel) {
    delta = 4 - currentLevel;
  }

  // create + assign new level
  if (delta != 0) {
    level = LevelFactory::create(currentLevel + delta);
  }
}

// replace current block
bool Player::replaceCurrent(BlockType type) {
  // check if block exists
  if (!currentBlock) {
    return false;
  }

  // create replacement block with specified type
  const Block replacement = Block::create(type, level->getNumber());

  // check if replacement block fits on board
  if (!board.fits(replacement)) {
    return false;
  }

  currentBlock = replacement;
  return true;
}

void Player::forceCurrent(BlockType type) {
  if (currentBlock && !replaceCurrent(type)) {
    lose();
  }
}

// use predefined block sequence
void Player::useSequence(const std::string &filename) {
  // enable override sequence at levels 3 and 4
  if (level->getNumber() >= 3) {
    overrideSequence.load(filename);
    randomEnabled = false;
  }
}

// resume random block generation
void Player::useRandom() {
  // check if level 3 or higher
  if (level->getNumber() >= 3) {
    randomEnabled = true;
  }
}

// apply effect
void Player::applyEffect(std::unique_ptr<SpecialEffect> effect) {
  // if the effect exists, add it to list of effects
  if (effect) {
    effects.push_back(std::move(effect));
  }
}

// get board view
BoardView Player::getBoardView() const {
  BoardView view{};
  const auto &cells = board.getCells();

  // loop through each cell
  for (std::size_t row = 0; row < view.size(); ++row) {
    for (std::size_t col = 0; col < view[row].size(); ++col) {
      // fill current cell with the corresponding block type
      view[row][col] = cells[row][col].type;
    }
  }

  if (currentBlock) {
    constexpr char symbols[] = {'I', 'J', 'L', 'O', 'S', 'Z', 'T'};
    const char symbol = symbols[static_cast<int>(currentBlock->getType())];
    for (const auto &position : currentBlock->getCoordinates()) {
      view[position.row][position.col] = symbol;
    }
  }

  for (const auto &effect : effects) {
    effect->mask(view);
  }
  return view;
}

// get the next block as a 4 by 4 preview
std::array<std::array<char, 4>, 4> Player::getNextBlockView() const {
  std::array<std::array<char, 4>, 4> preview{};
  for (auto &row : preview) {
    row.fill(' ');
  }
  if (nextBlock) {
    constexpr char symbols[] = {'I', 'J', 'L', 'O', 'S', 'Z', 'T'};
    const char symbol = symbols[static_cast<int>(nextBlock->getType())];
    int minRow = 18;
    int minCol = 11;
    for (const auto &position : nextBlock->getCoordinates()) {
      if (position.row < minRow) minRow = position.row;
      if (position.col < minCol) minCol = position.col;
    }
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

// get the current difficulty level
int Player::getLevel() const { return level->getNumber(); }

// getter for [score]
int Player::getScore() const { return score; }

// getter for [lost]
bool Player::hasLost() const { return lost; }

// returns the type of the next block, if there is one
std::optional<BlockType> Player::getNextBlockType() const {
  if (!nextBlock.has_value()) {
    return std::nullopt;
  }
  return nextBlock->getType();
}
