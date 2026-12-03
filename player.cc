export module player;

import <memory>;
import <array>;
import <optional>;
import <string>;
import <vector>;
import block;
import blocksequence;
import board;
import boardview;
import level;
import specialeffect;
import types;

// stores one player's board, blocks, score, and level
export class Player {
  // the player's game board and current difficulty level
  Board board;
  std::unique_ptr<Level> level;

  // stores the block currently being played and the next block preview
  std::optional<Block> currentBlock;
  std::optional<Block> nextBlock;

  // holds any special effects currently affecting the player
  std::vector<std::unique_ptr<SpecialEffect>> effects;

  // stores the block sequences used at level 0 and at higher levels
  BlockSequence level0Sequence;
  BlockSequence overrideSequence;

  // controls whether levels 3 and 4 use random block generation
  bool randomEnabled = true;

  // tracks the player's score and consecutive blocks dropped without clearing a row
  int score = 0;
  int blocksSinceClear = 0;

  // indicates whether the player has lost the game
  bool lost = false;

  // generates a new block based on the current level and block-generation settings
  Block generateBlock();

  // places a block on the board and prepares the next block
  bool spawn(Block startingBlock);

  // clears the active blocks and marks the player as having lost
  void lose();

  // applies the automatic downward movement required by higher-level blocks
  bool applyLevelHeaviness(Block &block);

  // applies active special effects after a movement
  bool applyMotionEffects(Block &block, Motion motion);

 public:
  // creates a player and loads the level 0 block sequence
  explicit Player(const std::string &level0Filename);

  // generates and places the first block to begin the game
  bool beginGame();

  // moves the current block and reports whether it moved
  bool move(Motion motion, int count = 1);

  // moves the current block and also reports whether a special effect forced a drop
  bool move(Motion motion, int count, std::optional<DropResult> &forcedDrop);

  // rotates the current block by the requested number of times
  bool rotate(Rotation rotation, int count = 1);

  // drops the current block, updates the board, and calculates the resulting score
  DropResult drop();

  // changes the player's difficulty level by the requested amount
  void changeLevel(int delta);

  // replaces the current block with a block of the specified type
  bool replaceCurrent(BlockType type);

  // forces the current block to the specified type
  void forceCurrent(BlockType type);

  // adds a special effect to the player's active effects
  void applyEffect(std::unique_ptr<SpecialEffect> effect);

  // returns a display-ready view of the player's board
  BoardView getBoardView() const;

  // returns the next block as a 4-by-4 preview
  std::array<std::array<char, 4>, 4> getNextBlockView() const;

  // returns the player's current difficulty level
  int getLevel() const;

  // loads a block sequence for use at levels 3 and 4
  void useSequence(const std::string &filename);

  // switches back to random block generation at levels 3 and 4
  void useRandom();

  // returns the player's current score
  int getScore() const;

  // returns the type of the next block, if one exists
  std::optional<BlockType> getNextBlockType() const;

  // reports whether the player has lost
  bool hasLost() const;
};
