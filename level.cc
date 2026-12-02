export module level;

import <optional>;
import block;
import board;
import types;

export class Level {
  int number;

  virtual BlockType chooseType(std::optional<BlockType> scriptedType) = 0;

 protected:
  explicit Level(int number);
  static int drawTicket(int ticketCount);

 public:
  virtual ~Level() = default;

  int getNumber() const;
  Block generate(std::optional<BlockType> scriptedType);
  virtual DropResult afterDrop(Board &board, int blocksSinceClear);
};
