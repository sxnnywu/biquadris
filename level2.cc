export module level2;

import <optional>;
import level;
import types;

export class Level2 : public Level {
  BlockType chooseType(std::optional<BlockType>) override;

 public:
  Level2();
};
