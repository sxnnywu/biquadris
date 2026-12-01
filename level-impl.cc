module level;

import <cstdlib>;
import <memory>;
import <optional>;
import <stdexcept>;
import block;
import level0;
import level1;
import level2;
import types;

// constructor
Level::Level(int number) : number{number} {}

// getter for [number]
int Level::getNumber() const {
  return number;
}

// generate next block
Block Level::generate(std::optional<BlockType> scriptedType) {

  // get block type based on level
  const BlockType type = chooseType(scriptedType);

  // new block created using specified blocktype + level
  return Block::create(type, number);
}

// draw ticket
int Level::drawTicket(int ticketCount) {

  // round RAND_MAX down so limit is
  // highest possible multiple of the ticket count
  const int limit = RAND_MAX - RAND_MAX % ticketCount;

  // redraw until the number is below the limit
  int draw = std::rand();
  while (draw >= limit) {
    draw = std::rand();
  }
  return draw % ticketCount;
}

// create specific level
std::unique_ptr<Level> Level::create(int number) {
  switch (number) {
    case 0:
      return std::make_unique<Level0>();
    case 1:
      return std::make_unique<Level1>();
    case 2:
      return std::make_unique<Level2>();
    // TODO: other levels
    default:
      throw std::invalid_argument{"Only levels 0 through 2 are implemented"};
  }
}
