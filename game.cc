export module game;

import observer;
import gameview;
import commandinterpreter;
import player;
import types;

import <array>;
import <memory>;
import <string>;
import <vector>;

export class Game {
    std::vector<Observer*> observers;
    std::array<std::unique_ptr<Player>, 2> players;
    GameView view;
    int activePlayer = 0;
    int highScore = 0;
    int startLevel = 0;
    std::string scriptFile1;
    std::string scriptFile2;
    bool gameOver = false;

    void updateView(bool notify = true);
    void finishTurn(bool notify = true);
    void handleDrop(const DropResult &result, bool notify = true);
    void execute(const Command &command);

public:
    Game(int startLevel, const std::string &scriptFile1,
         const std::string &scriptFile2);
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
