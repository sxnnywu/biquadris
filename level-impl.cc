module level;

import <cstdlib>;
import <optional>;
import block;
import board;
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

// after drop
DropResult Level::afterDrop(Board &, int) {
  return {};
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
