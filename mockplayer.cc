export module mockplayer;

import playerinterface;
import gameview;
import <string>;

// provides a lightweight player implementation for testing the Game class
export class MockPlayer : public PlayerInterface {
    // stores the mock player's current display information and game state
    PlayerView view;
    bool gameOver = false;

public:
    // creates a mock player with the specified starting level
    MockPlayer(int startLevel = 0);

    // implements the basic movement actions from PlayerInterface
    PlayerActionResult moveLeft() override;
    PlayerActionResult moveRight() override;
    PlayerActionResult moveDown() override;

    // implements the rotation and drop actions
    PlayerActionResult rotateClockwise() override;
    PlayerActionResult rotateCounterclockwise() override;
    PlayerActionResult drop() override;

    // changes the mock player's current level
    void levelUp() override;
    void levelDown() override;

    // switches between a block sequence and random block generation
    bool useSequence(const std::string &filename) override;
    void useRandom() override;

    // checks whether the requested block type can replace the current block
    bool replaceCurrent(char blockType) override;

    // provides the current player information and score
    PlayerView getView() const override;
    int getScore() const override;

    // reports whether the mock player has lost the game
    bool isGameOver() const override;

    // restores the mock player to its initial state
    void reset(int startLevel) override;
};
