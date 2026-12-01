export module game;
import observer;
import gameview;
import playerinterface;
import commandinterpreter;
import <vector>;
import <memory>;

export class Game {
    std::vector<Observer*> observers;
    std::vector<std::unique_ptr<PlayerInterface>> players;

    GameView view;

    int activePlayer = 0;
    int highScore = 0;
    int startLevel = 0;

    bool gameOver = false;

    void updateView();
    void finishTurn();
    void handleResult(PlayerActionResult result);

public:
    Game(int startLevel = 0);

    void attach(Observer &observer);
    void detach(Observer &observer);
    void redraw();

    void updateHighScore(int score);
    int getHighScore() const;
    int getActivePlayer() const;

    void switchPlayer();
    bool isGameOver() const;

    void endGame();
    void restart();

    void executeCommand(const Command &command);
};
