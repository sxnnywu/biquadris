module level0;

import <optional>;
import types;

// constructor
Level0::Level0() : Level{0} {}

// get block type from player's script
BlockType Level0::chooseType(std::optional<BlockType> scriptedType) {
  return scriptedType.value();
}
