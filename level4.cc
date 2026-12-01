export module level4;

import board;
import level3;
import types;

export class Level4 : public Level3 {
 public:
  Level4();
  DropResult afterDrop(Board &board, int blocksSinceClear) override;
};
