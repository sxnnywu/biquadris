export module blocksequence;

import <cstddef>;
import <vector>;
import types;

export class BlockSequence {
  std::vector<BlockType> blocks;
  std::size_t nextIndex = 0;

 public:
  BlockType next();
};