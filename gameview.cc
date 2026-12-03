export module gameview;

import <array>;
import <string>;

// stores the information needed to display one player's board and status
export struct PlayerView {
    // the player's current level and score
    int level = 0;
    int score = 0;

    // stores the board as 18 rows with 11 columns each
    // each character represents the contents of one board cell
    std::array<std::array<char, 11>, 18> cells{};

    // stores the next block as a 4-by-4 character grid
    std::array<std::array<char, 4>, 4> nextBlock{};

    // indicates whether this player has lost the game
    bool lost = false;
};

// stores the information about the full game that observers need
export struct GameView {
    // contains the board and status information for both players
    std::array<PlayerView, 2> players{};

    // tracks the highest score and identifies the active player
    int highScore = 0;
    int activePlayer = 0;

    // indicates whether the game has ended
    bool gameOver = false;

    // stores an error message when a command cannot be completed
    std::string commandError;
};
