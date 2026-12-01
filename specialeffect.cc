export module specialeffect;

import block;
import board;
import boardview;
import types;

export class SpecialEffect {
 public:
  virtual ~SpecialEffect() = default;
  virtual bool afterMotion(Board &, Block &, Motion) { return true; }
  virtual void mask(BoardView &) const {}
};
