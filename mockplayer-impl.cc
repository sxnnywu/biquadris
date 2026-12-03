module mockplayer;

import playerinterface;
import gameview;
import <string>;

using namespace std;

// creates a mock player with the requested starting level
MockPlayer::MockPlayer(int startLevel) {
    view.level = startLevel;
}

// mock movement actions return success without changing the board
PlayerActionResult MockPlayer::moveLeft() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::moveRight() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::moveDown() {
    return PlayerActionResult::Success;
}

// mock rotation actions return success without changing the board
PlayerActionResult MockPlayer::rotateClockwise() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::rotateCounterclockwise() {
    return PlayerActionResult::Success;
}

// simulates a successful drop without modifying the mock player's state
PlayerActionResult MockPlayer::drop() {
    return PlayerActionResult::Success;
}

// increases the player's level, up to the maximum level of 4
void MockPlayer::levelUp() {
    if (view.level < 4) ++view.level;
}

// decreases the player's level, without going below level 0
void MockPlayer::levelDown() {
    if (view.level > 0) --view.level;
}

// reports success when a non-empty sequence filename is provided
bool MockPlayer::useSequence(const string &filename) {
    return !filename.empty();
}

// mock implementation does not need to change the random block settings
void MockPlayer::useRandom() {}

// checks whether the requested block type is one of the seven valid types
bool MockPlayer::replaceCurrent(char blockType) {
    return blockType == 'I' || blockType == 'J' ||
           blockType == 'L' || blockType == 'O' ||
           blockType == 'S' || blockType == 'T' ||
           blockType == 'Z';
}

// returns a copy of the current player view
PlayerView MockPlayer::getView() const {
    return view;
}

// returns the score stored in the player view
int MockPlayer::getScore() const {
    return view.score;
}

// reports whether the mock player has been marked as game over
bool MockPlayer::isGameOver() const {
    return gameOver;
}

// resets the mock player's view and game-over state
void MockPlayer::reset(int startLevel) {
    view = PlayerView{};
    view.level = startLevel;
    gameOver = false;
}
