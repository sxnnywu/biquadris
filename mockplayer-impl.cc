module mockplayer;
import playerinterface;
import gameview;
import <string>;

using namespace std;

MockPlayer::MockPlayer(int startLevel) {
    view.level = startLevel;
}

PlayerActionResult MockPlayer::moveLeft() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::moveRight() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::moveDown() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::rotateClockwise() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::rotateCounterclockwise() {
    return PlayerActionResult::Success;
}

PlayerActionResult MockPlayer::drop() {
    return PlayerActionResult::Success;
}

void MockPlayer::levelUp() {
    if (view.level < 4) ++view.level;
}

void MockPlayer::levelDown() {
    if (view.level > 0) --view.level;
}

bool MockPlayer::useSequence(const string &filename) {
    return !filename.empty();
}

void MockPlayer::useRandom() {}

bool MockPlayer::replaceCurrent(char blockType) {
    return blockType == 'I' || blockType == 'J' ||
           blockType == 'L' || blockType == 'O' ||
           blockType == 'S' || blockType == 'T' ||
           blockType == 'Z';
}

PlayerView MockPlayer::getView() const {
    return view;
}

int MockPlayer::getScore() const {
    return view.score;
}

bool MockPlayer::isGameOver() const {
    return gameOver;
}

void MockPlayer::reset(int startLevel) {
    view = PlayerView{};
    view.level = startLevel;
    gameOver = false;
}
