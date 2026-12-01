export module player;

import <memory>;
import <string>;
import <vector>;
import blocksequence;
import board;
import level;
import specialeffect;

export class Player {
  Board board;
  std::unique_ptr<Level> level;
  std::vector<std::unique_ptr<SpecialEffect>> effects;
  BlockSequence level0Sequence;
  BlockSequence overrideSequence;
  int score = 0;

 public:
  explicit Player(const std::string &level0Filename);
};
