module player;

import <string>;
import level;

// constructor
Player::Player(const std::string &level0Filename)
    : level{Level::create(0)} {

  // load block sequence for level 0 file
  level0Sequence.load(level0Filename);
}