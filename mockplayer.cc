export module mockplayer;
import playerinterface;
import gameview;
import <string>;

// temporary player used to test the Game class
export class MockPlayer : public PlayerInterface {
    PlayerView view;
    bool gameOver = false;

public:
    MockPlayer(int startLevel = 0);

    PlayerActionResult moveLeft() override;
    PlayerActionResult moveRight() override;
    PlayerActionResult moveDown() override;
    PlayerActionResult rotateClockwise() override;
    PlayerActionResult rotateCounterclockwise() override;
    PlayerActionResult drop() override;

    void levelUp() override;
    void levelDown() override;

    bool useSequence(const std::string &filename) override;
    void useRandom() override;
    bool replaceCurrent(char blockType) override;

    PlayerView getView() const override;
    int getScore() const override;
    bool isGameOver() const override;

    void reset(int startLevel) override;
};
