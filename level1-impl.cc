module level1;

import <cstdlib>;
import <optional>;
import types;

// constructor
Level1::Level1() : Level{1} {}

// choose next block type 
BlockType Level1::chooseType(std::optional<BlockType>) {

  // 12 tickets to draw from
  constexpr int ticketCount = 12;
  constexpr BlockType tickets[ticketCount] = {
      BlockType::I, BlockType::I, BlockType::J, BlockType::J,
      BlockType::L, BlockType::L, BlockType::O, BlockType::O,
      BlockType::T, BlockType::T, BlockType::S, BlockType::Z,
  };

  // round RAND_MAX down so that limit is
  // largest possible multiple of 12
  constexpr int limit = RAND_MAX - RAND_MAX % ticketCount;

  // draw random numbers until it falls below limit
  int draw = std::rand();
  while (draw >= limit) {
    draw = std::rand();
  }

  // return corresponding block type
  return tickets[draw % ticketCount];
}
