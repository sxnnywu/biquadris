module level3;

import <optional>;
import types;

Level3::Level3() : Level3{3} {}

// constructor
Level3::Level3(int number) : Level{number} {}

// choose block type
BlockType Level3::chooseType(std::optional<BlockType> scriptedType) {
  if (scriptedType) {
    return scriptedType.value();
  }

  // give S + Z two tickets each, and every other shape one ticket.
  constexpr int ticketCount = 9;
  constexpr BlockType tickets[ticketCount] = {
      BlockType::I, BlockType::J, BlockType::L, BlockType::O,
      BlockType::S, BlockType::S, BlockType::Z, BlockType::Z, BlockType::T,
  };
  return tickets[drawTicket(ticketCount)];
}
