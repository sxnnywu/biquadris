module game;
import observer;
import gameview;
import playerinterface;
import mockplayer;
import commandinterpreter;
import <iostream>;
import <memory>;
import <vector>;

using namespace std;

// creates a game with two temporary players
Game::Game(int startLevel) : startLevel{startLevel} {
    players.push_back(make_unique<MockPlayer>(startLevel));
    players.push_back(make_unique<MockPlayer>(startLevel));

    updateView();
}

// registers a display to receive updates
void Game::attach(Observer &observer) {
    observers.push_back(&observer);
    redraw();
}

// removes a display from the observer list
void Game::detach(Observer &observer) {
    for (auto it = observers.begin(); it != observers.end(); ++it) {
        if (*it == &observer) {
            observers.erase(it);
            return;
        }
    }
}

// sends the current game view to every display
void Game::redraw() {
    for (Observer *observer : observers) {
        observer->update(view);
    }
}

// refreshes the information displayed for both players
void Game::updateView() {
    for (int i = 0; i < 2; ++i) {
        view.players[i] = players[i]->getView();
    }

    view.highScore = highScore;
    redraw();
}

// changes the active player
void Game::switchPlayer() {
    if (!gameOver) {
        activePlayer = 1 - activePlayer;
        updateView();
    }
}

// completes a player's turn
void Game::finishTurn() {
    updateHighScore(players[activePlayer]->getScore());

    if (players[activePlayer]->isGameOver()) {
        gameOver = true;
        updateView();
        return;
    }

    activePlayer = 1 - activePlayer;
    updateView();
}

// handles the result of a player action
void Game::handleResult(PlayerActionResult result) {
    if (result == PlayerActionResult::GameOver) {
        gameOver = true;
    } else if (result == PlayerActionResult::BlockLocked) {
        finishTurn();
        return;
    }

    updateHighScore(players[activePlayer]->getScore());
    updateView();
}

// updates the high score when a player earns a higher score
void Game::updateHighScore(int score) {
    if (score > highScore) {
        highScore = score;
        view.highScore = highScore;
        redraw();
    }
}

int Game::getHighScore() const {
    return highScore;
}

int Game::getActivePlayer() const {
    return activePlayer + 1;
}

bool Game::isGameOver() const {
    return gameOver;
}

// ends the current game
void Game::endGame() {
    gameOver = true;
    updateView();
}

// resets both players and starts a new game
void Game::restart() {
    players[0]->reset(startLevel);
    players[1]->reset(startLevel);

    activePlayer = 0;
    gameOver = false;

    updateView();
}

// executes a parsed command for the active player
void Game::executeCommand(const Command &command) {
    if (command.type == CommandType::Restart) {
        restart();
        cout << "Game restarted\n";
        return;
    }

    if (gameOver) {
        cout << "Game over. Enter restart to play again.\n";
        return;
    }

    PlayerInterface &player = *players[activePlayer];
    PlayerActionResult result = PlayerActionResult::Success;

    switch (command.type) {
        case CommandType::Left:
            for (int i = 0; i < command.multiplier; ++i) {
                result = player.moveLeft();
                if (result != PlayerActionResult::Success) break;
            }
            break;

        case CommandType::Right:
            for (int i = 0; i < command.multiplier; ++i) {
                result = player.moveRight();
                if (result != PlayerActionResult::Success) break;
            }
            break;

        case CommandType::Down:
            for (int i = 0; i < command.multiplier; ++i) {
                result = player.moveDown();
                if (result != PlayerActionResult::Success) break;
            }
            break;

        case CommandType::Clockwise:
            for (int i = 0; i < command.multiplier; ++i) {
                result = player.rotateClockwise();
                if (result != PlayerActionResult::Success) break;
            }
            break;

        case CommandType::Counterclockwise:
            for (int i = 0; i < command.multiplier; ++i) {
                result = player.rotateCounterclockwise();
                if (result != PlayerActionResult::Success) break;
            }
            break;

        case CommandType::Drop:
            result = player.drop();
            break;

        case CommandType::LevelUp:
            for (int i = 0; i < command.multiplier; ++i) {
                player.levelUp();
            }
            break;

        case CommandType::LevelDown:
            for (int i = 0; i < command.multiplier; ++i) {
                player.levelDown();
            }
            break;

        case CommandType::NoRandom:
        case CommandType::Sequence:
            if (!player.useSequence(command.argument)) {
                cout << "Could not open sequence file\n";
            }
            break;

        case CommandType::Random:
            player.useRandom();
            break;

        case CommandType::ReplaceBlock:
            if (!player.replaceCurrent(command.blockType)) {
                cout << "Could not replace current block\n";
            }
            break;

        case CommandType::Restart:
            break;

        case CommandType::Invalid:
            cout << "Invalid command\n";
            break;
    }

    handleResult(result);
}
