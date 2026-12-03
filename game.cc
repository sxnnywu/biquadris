export module game;

import observer;
import gameview;
import commandinterpreter;
import player;
import types;

import <array>;
import <functional>;
import <memory>;
import <string>;
import <vector>;

// identifies the special action selected by a player
export enum class SpecialActionType {
    None,  // no special action
    Blind, // temporarily hides part of the opponent's board
    Heavy, // applies the heavy block effect to the opponent
    Force  // forces the opponent's current block to a selected type
};

// stores the selected special action and its optional block type
export struct SpecialAction {
    SpecialActionType type = SpecialActionType::None;
    char blockType = '\0'; // used when the selected action is Force
};

// parses a special-action input and returns the corresponding action
export SpecialAction parseSpecialAction(const std::string &input);

// checks and returns a valid block letter, or '\0' if the input is invalid
export char parseForcePiece(const std::string &input);

// owns the players and coordinates the overall game state
export class Game {
    // observers that receive updates whenever the game view changes
    std::vector<Observer*> observers;

    // the two players taking part in the game
    std::array<std::unique_ptr<Player>, 2> players;

    // shared information used by the display and other observers
    GameView view;

    // tracks whose turn it is; player 0 starts the game
    int activePlayer = 0;
    unsigned long long turnVersion = 0;

    // stores the highest score achieved during the game
    int highScore = 0;

    // remembers the level to use when restarting
    int startLevel = 0;

    // stores the script files used to initialize each player's blocks
    std::string scriptFile1;
    std::string scriptFile2;

    // tracks whether the game has ended
    bool gameOver = false;

    // function used to choose a special action after clearing enough rows
    std::function<SpecialAction()> chooseSpecialAction;
    std::vector<std::string> activeSequences;

    // updates the shared game view and optionally notifies observers
    void updateView(bool notify = true);

    // completes a turn, updates the high score, and switches players if needed
    void finishTurn(bool notify = true);

    // handles a completed drop and any special action it produces
    void handleDrop(const DropResult &result, bool notify = true);

    // performs the action represented by a parsed command
    void execute(const Command &command);

public:
    // creates the game with the selected starting level and script files
    Game(int startLevel, const std::string &scriptFile1,
         const std::string &scriptFile2);

    // registers an observer so it can receive game updates
    void attach(Observer &observer);

    // removes an observer from the game's update list
    void detach(Observer &observer);

    // sends the current game view to all registered observers
    void redraw();

    // updates the high score if the supplied score is higher
    void updateHighScore(int score);

    // returns the current high score
    int getHighScore() const;

    // returns the active player's number
    int getActivePlayer() const;

    unsigned long long getTurnVersion() const;

    // switches the active player when the game is still running
    void switchPlayer();

    // reports whether the game has ended
    bool isGameOver() const;

    // ends the game
    void endGame();

    // resets the players and game state to the starting configuration
    void restart();

    // sets the function used to choose a special action
    void setSpecialActionChooser(std::function<SpecialAction()> chooser);

    // checks and executes a command entered by the player
    void executeCommand(const Command &command);
};
