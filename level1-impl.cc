module level1;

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

  // return corresponding block type
  return tickets[drawTicket(ticketCount)];
}
