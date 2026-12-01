export module level3;

import <optional>;
import level;
import types;

export class Level3 : public Level {
  BlockType chooseType(std::optional<BlockType> scriptedType) override;

 protected:
  explicit Level3(int number);

 public:
  Level3();
};
