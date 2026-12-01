export module playerinterface;
import gameview;
import <string>;

export enum class PlayerActionResult {
    Success,
    BlockLocked,
    GameOver,
    Failed
};

export class PlayerInterface {
public:
    virtual PlayerActionResult moveLeft() = 0;
    virtual PlayerActionResult moveRight() = 0;
    virtual PlayerActionResult moveDown() = 0;
    virtual PlayerActionResult rotateClockwise() = 0;
    virtual PlayerActionResult rotateCounterclockwise() = 0;
    virtual PlayerActionResult drop() = 0;

    virtual void levelUp() = 0;
    virtual void levelDown() = 0;

    virtual bool useSequence(const std::string &filename) = 0;
    virtual void useRandom() = 0;
    virtual bool replaceCurrent(char blockType) = 0;

    virtual PlayerView getView() const = 0;
    virtual int getScore() const = 0;
    virtual bool isGameOver() const = 0;

    virtual void reset(int startLevel) = 0;

    virtual ~PlayerInterface() = default;
};
