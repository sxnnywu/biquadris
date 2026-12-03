export module blocksequence;

import <cstddef>;
import <string>;
import <vector>;
import types;

export class BlockSequence {
  std::vector<BlockType> blocks;
  std::size_t nextIndex = 0;

 public:
  void load(const std::string &filename);
  BlockType next();
};
