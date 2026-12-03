export module gameview;

import <array>;
import <string>;

export struct PlayerView {
    int level = 0;
    int score = 0;

    std::array<std::array<char, 11>, 18> cells{};
    std::array<std::array<char, 4>, 4> nextBlock{};

    bool lost = false;
};

export struct GameView {
    std::array<PlayerView, 2> players{};

    int highScore = 0;
    int activePlayer = 0;

    bool gameOver = false;
    std::string commandError;
};
