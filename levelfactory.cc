export module levelfactory;

import <memory>;
import <stdexcept>;
import level;
import level0;
import level1;
import level2;
import level3;
import level4;

// creates the appropriate level object
export class LevelFactory {
 public:
  static std::unique_ptr<Level> create(int number) {
    switch (number) {
      case 0:
        return std::make_unique<Level0>();
      case 1:
        return std::make_unique<Level1>();
      case 2:
        return std::make_unique<Level2>();
      case 3:
        return std::make_unique<Level3>();
      case 4:
        return std::make_unique<Level4>();
      default:
        throw std::invalid_argument{"Level must be between 0 and 4"};
    }
  }
};
