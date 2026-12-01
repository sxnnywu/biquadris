export module player;

import <memory>;
import <optional>;
import <string>;
import <vector>;
import block;
import blocksequence;
import board;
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
  bool lost = false;

  Block generateBlock();
  bool spawn(Block startingBlock);

 public:
  explicit Player(const std::string &level0Filename);
  bool beginGame();
  bool move(Motion motion, int count = 1);
  bool rotate(Rotation rotation, int count = 1);
  DropResult drop();
  void changeLevel(int delta);
  // Returns false if there is no current block or the replacement cannot spawn.
  bool replaceCurrent(BlockType type);
  void useSequence(const std::string &filename);
  void useRandom();
  int getScore() const;
  bool hasLost() const;
};
