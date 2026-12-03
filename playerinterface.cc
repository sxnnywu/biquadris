export module playerinterface;

import gameview;
import <string>;

// represents the possible outcomes of an action performed by a player
export enum class PlayerActionResult {
    Success,    // the action was completed successfully
    BlockLocked, // the block was locked into place
    GameOver,   // the action resulted in the end of the game
    Failed      // the action could not be completed
};

// provides a common interface for different player implementations
export class PlayerInterface {
public:
    // movement actions for the current block
    virtual PlayerActionResult moveLeft() = 0;
    virtual PlayerActionResult moveRight() = 0;
    virtual PlayerActionResult moveDown() = 0;

    // rotation and drop actions for the current block
    virtual PlayerActionResult rotateClockwise() = 0;
    virtual PlayerActionResult rotateCounterclockwise() = 0;
    virtual PlayerActionResult drop() = 0;

    // increases or decreases the player's current level
    virtual void levelUp() = 0;
    virtual void levelDown() = 0;

    // controls how blocks are generated during the game
    virtual bool useSequence(const std::string &filename) = 0;
    virtual void useRandom() = 0;

    // replaces the current block with the specified block type
    virtual bool replaceCurrent(char blockType) = 0;

    // provides access to the player's current state and score
    virtual PlayerView getView() const = 0;
    virtual int getScore() const = 0;

    // reports whether the player has lost or the game has ended
    virtual bool isGameOver() const = 0;

    // resets the player to the specified starting level
    virtual void reset(int startLevel) = 0;

    // allows derived player objects to be safely destroyed through a base-class pointer
    virtual ~PlayerInterface() = default;
};
