export module level0;

import <optional>;
import level;
import types;

export class Level0 : public Level {
  BlockType chooseType(std::optional<BlockType> scriptedType) override;

 public:
  Level0();
};
