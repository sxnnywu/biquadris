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

export class Player {
  Board board;
  std::unique_ptr<Level> level;
  std::optional<Block> currentBlock;
  std::optional<Block> nextBlock;
  std::vector<std::unique_ptr<SpecialEffect>> effects;
  BlockSequence level0Sequence;
  BlockSequence overrideSequence;
  bool randomEnabled = true;
  int score = 0;
  int blocksSinceClear = 0;
  bool lost = false;

  Block generateBlock();
  bool spawn(Block startingBlock);
  void lose();
  bool applyLevelHeaviness(Block &block);
  bool applyMotionEffects(Block &block, Motion motion);

 public:
  explicit Player(const std::string &level0Filename);
  bool beginGame();
  bool move(Motion motion, int count = 1);
  bool move(Motion motion, int count, std::optional<DropResult> &forcedDrop);
  bool rotate(Rotation rotation, int count = 1);
  DropResult drop();
  void changeLevel(int delta);
  bool replaceCurrent(BlockType type);
  void forceCurrent(BlockType type);
  void applyEffect(std::unique_ptr<SpecialEffect> effect);
  BoardView getBoardView() const;
  std::array<std::array<char, 4>, 4> getNextBlockView() const;
  int getLevel() const;
  void useSequence(const std::string &filename);
  void useRandom();
  int getScore() const;
  std::optional<BlockType> getNextBlockType() const;
  bool hasLost() const;
};
