export module level1;

import <optional>;
import level;
import types;

export class Level1 : public Level {
  BlockType chooseType(std::optional<BlockType>) override;

 public:
  Level1();
};
