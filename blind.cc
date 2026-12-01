export module blind;

import boardview;
import specialeffect;

export class Blind : public SpecialEffect {
 public:
  void mask(BoardView &view) const override;
};
