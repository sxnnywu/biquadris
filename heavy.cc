export module heavy;

import block;
import board;
import specialeffect;
import types;

export class Heavy : public SpecialEffect {
 public:
  bool afterMotion(Board &board, Block &block, Motion motion) override;
};
