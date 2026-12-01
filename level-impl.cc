module level;

import <memory>;
import <optional>;
import <stdexcept>;
import block;
import level0;
import types;

// constructor
Level::Level(int number) : number{number} {}

// getter for [number]
int Level::getNumber() const {
  return number;
}

// generate next block
Block Level::generate(std::optional<BlockType> scriptedType) {

  // get block type from player's script
  const BlockType type = chooseType(scriptedType);

  // new block created using specified blocktype + level
  return Block::create(type, number);
}

// create specific level
std::unique_ptr<Level> Level::create(int number) {

  // level 0
  if (number == 0) {
    return std::make_unique<Level0>();
  }
  // TODO: other levels
  throw std::invalid_argument{"Only level 0 is implemented"};
}
