module level2;

import <optional>;
import types;

// constructor
Level2::Level2() : Level{2} {}

// choose block type
BlockType Level2::chooseType(std::optional<BlockType>) {

  // 7 types to choose from with equal weighting
  constexpr int ticketCount = 7;
  constexpr BlockType tickets[ticketCount] = {
      BlockType::I, BlockType::J, BlockType::L, BlockType::O,
      BlockType::S, BlockType::Z, BlockType::T,
  };
  return tickets[drawTicket(ticketCount)];
}
