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
  int score = 0;

  Block generateBlock();

 public:
  explicit Player(const std::string &level0Filename);
  bool beginGame();
  bool move(Motion motion, int count = 1);
  bool rotate(Rotation rotation, int count = 1);
  DropResult drop();
};
