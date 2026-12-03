module game;

import observer;
import gameview;
import commandinterpreter;
import player;
import types;
import boardview;
import heavy;
import blind;

import <array>;
import <fstream>;
import <functional>;
import <iostream>;
import <memory>;
import <optional>;
import <stdexcept>;
import <string>;
import <utility>;
import <vector>;

using namespace std;

// helpers for parsing special actions and executing command sequences
namespace {

// removes the active file when this sequence finishes
struct SequenceGuard {
  vector<string> &active;
  ~SequenceGuard() { active.pop_back(); }
};

// converts a block letter entered by the user into its BlockType value
BlockType toBlockType(char symbol) {
  switch (symbol) {
    case 'I':
      return BlockType::I;
    case 'J':
      return BlockType::J;
    case 'L':
      return BlockType::L;
    case 'O':
      return BlockType::O;
    case 'S':
      return BlockType::S;
    case 'Z':
      return BlockType::Z;
    default:
      return BlockType::T;
  }
}

// characters that are treated as whitespace when reading special actions
const string whitespace = " \t\r\n\f\v";

// removes whitespace from the beginning and end of an input string
string trimSpecialInput(const string &input) {
  const auto first = input.find_first_not_of(whitespace);
  if (first == string::npos) return {};
  return input.substr(first, input.find_last_not_of(whitespace) - first + 1);
}

// asks the user which special action should be applied
SpecialAction readSpecialAction() {
  cout << "Special action (blind, heavy, force [piece], or none): ";
  string line;
  getline(cin >> ws, line);
  SpecialAction action = parseSpecialAction(line);

  // if force was selected without a block type, ask for one separately
  if (action.type == SpecialActionType::Force && action.blockType == '\0') {
    cout << "Block type (I, J, L, O, S, Z, T): ";
    if (getline(cin >> ws, line)) action.blockType = parseForcePiece(line);
  }
  return action;
}

}  // namespace

// checks that the input contains exactly one valid block letter
// returns '\0' when the input is invalid
char parseForcePiece(const string &input) {
  const string trimmedInput = trimSpecialInput(input);
  if (trimmedInput.size() != 1) return '\0';

  // convert lowercase letters to uppercase before checking the block type
  char piece = trimmedInput.front();
  if (piece >= 'a' && piece <= 'z') piece -= 'a' - 'A';
  return string("IJLOSZT").find(piece) == string::npos ? '\0' : piece;
}

// converts the user's special-action input into a SpecialAction
SpecialAction parseSpecialAction(const string &input) {
  const string trimmedInput = trimSpecialInput(input);

  // check for special actions that do not need a block argument
  if (trimmedInput == "blind") return {SpecialActionType::Blind};
  if (trimmedInput == "heavy") return {SpecialActionType::Heavy};
  if (trimmedInput == "force") return {SpecialActionType::Force};

  // check for force followed by a valid block letter
  const auto separation = trimmedInput.find_first_of(whitespace);
  if (separation != string::npos &&
      trimmedInput.substr(0, separation) == "force") {
    const char piece = parseForcePiece(trimmedInput.substr(separation));
    if (piece != '\0') return {SpecialActionType::Force, piece};
  }

  // return the default action when the input does not match a valid option
  return {};
}

// creates both players, sets their starting levels, and prepares the initial view
Game::Game(int level, const string &scriptFile1, const string &scriptFile2)
    : startLevel{level}, scriptFile1{scriptFile1}, scriptFile2{scriptFile2} {
  players[0] = make_unique<Player>(scriptFile1);
  players[1] = make_unique<Player>(scriptFile2);
  players[0]->changeLevel(level);
  players[1]->changeLevel(level);
  players[0]->beginGame();
  players[1]->beginGame();
  updateView();
}

// registers an observer and immediately gives it the current game view
void Game::attach(Observer &observer) {
  observers.push_back(&observer);
  observer.update(view);
}

// removes the specified observer from the list of observers
void Game::detach(Observer &observer) {
  for (auto it = observers.begin(); it != observers.end(); ++it) {
    if (*it == &observer) {
      observers.erase(it);
      return;
    }
  }
}

// sends the current game view to every registered observer
void Game::redraw() {
  for (Observer *observer : observers) observer->update(view);
}

// copies the latest player and game information into the shared view
// optionally notifies observers after the view has been updated
void Game::updateView(bool notify) {
  for (int i = 0; i < 2; ++i) {
    PlayerView &out = view.players[i];
    out.level = players[i]->getLevel();
    out.score = players[i]->getScore();
    out.lost = players[i]->hasLost();

    // copy the player's board into the view
    BoardView board = players[i]->getBoardView();
    for (int row = 0; row < 18; ++row) {
      for (int col = 0; col < 11; ++col) out.cells[row][col] = board[row][col];
    }

    // copy the preview of the player's next block
    auto next = players[i]->getNextBlockView();
    for (int row = 0; row < 4; ++row) {
      for (int col = 0; col < 4; ++col)
        out.nextBlock[row][col] = next[row][col];
    }
  }

  // update information that applies to the game as a whole
  view.highScore = highScore;
  view.activePlayer = activePlayer;
  view.gameOver = gameOver;

  if (notify) {
    redraw();
  }
}

// changes whose turn it is, provided that the game is still active
void Game::switchPlayer() {
  if (!gameOver) {
    activePlayer = 1 - activePlayer;
    ++turnVersion;
    updateView();
  }
}

// keeps track of the highest score achieved so far
void Game::updateHighScore(int score) {
  if (score > highScore) highScore = score;
}

// completes the current player's turn and updates the game view
void Game::finishTurn(bool notify) {
  updateHighScore(players[activePlayer]->getScore());

  // end the game if either player has lost; otherwise, give the turn to the other player
  if (players[0]->hasLost() || players[1]->hasLost()) {
    gameOver = true;
  } else {
    activePlayer = 1 - activePlayer;
    ++turnVersion;
  }

  updateView(notify);
}

// stores the function used to choose a special action after clearing enough rows
void Game::setSpecialActionChooser(function<SpecialAction()> chooser) {
  chooseSpecialAction = std::move(chooser);
}

// handles the result of a drop, including any special action earned from clearing rows
void Game::handleDrop(const DropResult &result, bool notify) {
  // clearing at least two rows gives the player a special action to apply to the opponent
  if (result.rowsCleared >= 2) {
    if (chooseSpecialAction) {
      updateHighScore(players[activePlayer]->getScore());
      updateView();
    }

    // use the configured chooser when one exists; otherwise, ask through the console
    SpecialAction action = chooseSpecialAction ? chooseSpecialAction()
                                               : readSpecialAction();
    if (gameOver) return;

    Player &opponent = *players[1 - activePlayer];

    // apply the selected effect to the other player
    switch (action.type) {
      case SpecialActionType::Blind:
        opponent.applyEffect(make_unique<Blind>());
        break;
      case SpecialActionType::Heavy:
        opponent.applyEffect(make_unique<Heavy>());
        break;
      case SpecialActionType::Force:
        if (string{"IJLOSZT"}.find(action.blockType) != string::npos) {
          opponent.forceCurrent(toBlockType(action.blockType));
        }
        break;
      case SpecialActionType::None:
        break;
    }
  }

  finishTurn(notify);
}

// returns the current high score
int Game::getHighScore() const { return highScore; }

// returns the active player's number, using 1 and 2 instead of 0 and 1
int Game::getActivePlayer() const { return activePlayer + 1; }

unsigned long long Game::getTurnVersion() const { return turnVersion; }

// reports whether the game has ended
bool Game::isGameOver() const { return gameOver; }

// ends the game and updates the view
void Game::endGame() {
  gameOver = true;
  updateView();
}

// resets both players and restores the game to its initial state
void Game::restart() {
  players[0] = make_unique<Player>(scriptFile1);
  players[1] = make_unique<Player>(scriptFile2);
  players[0]->changeLevel(startLevel);
  players[1]->changeLevel(startLevel);
  players[0]->beginGame();
  players[1]->beginGame();

  activePlayer = 0;
  ++turnVersion;
  gameOver = false;
  view.commandError.clear();
  updateView();
}

// performs the action represented by a parsed command
void Game::execute(const Command &command) {
  view.commandError.clear();
  Player &p = *players[activePlayer];
  optional<DropResult> forcedDrop;

  // dispatch the command to the appropriate player operation
  switch (command.type) {
    case CommandType::Left:
      p.move(Motion::Left, command.multiplier, forcedDrop);
      break;
    case CommandType::Right:
      p.move(Motion::Right, command.multiplier, forcedDrop);
      break;
    case CommandType::Down:
      p.move(Motion::Down, command.multiplier, forcedDrop);
      break;
    case CommandType::Clockwise:
      p.rotate(Rotation::Clockwise, command.multiplier);
      break;
    case CommandType::Counterclockwise:
      p.rotate(Rotation::Counterclockwise, command.multiplier);
      break;

    case CommandType::Drop: {
      // process each requested drop, stopping if the game ends
      for (int i = 0; i < command.multiplier && !gameOver; i++) {
        DropResult result = players[activePlayer]->drop();

        // defer redraws until the command is complete or a special action is needed
        handleDrop(result, false);
      }

      updateView();
      return;
    }

    case CommandType::LevelUp:
      p.changeLevel(command.multiplier);
      break;
    case CommandType::LevelDown:
      p.changeLevel(-command.multiplier);
      break;

    case CommandType::NoRandom:
      try {
        p.useSequence(command.argument);
      } catch (const runtime_error &error) {
        view.commandError = string{"norandom: "} + error.what();
        cerr << view.commandError << '\n';
      }
      break;

    case CommandType::Random:
      p.useRandom();
      break;
    case CommandType::ReplaceBlock:
      p.replaceCurrent(toBlockType(command.blockType));
      break;

    case CommandType::Sequence: {
      bool alreadyActive = false;
      for (const string &name : activeSequences) {
        if (name == command.argument) {
          alreadyActive = true;
          break;
        }
      }
      // limit nesting even if the same file has different path names
      if (alreadyActive || activeSequences.size() >= 32) {
        view.commandError =
            "Recursive or too deeply nested command sequence: " +
            command.argument;
        cerr << view.commandError << '\n';
        break;
      }

      // open the file containing the commands to execute
      ifstream file{command.argument};
      if (!file) {
        cerr << "Could not open command sequence: " << command.argument << '\n';
        break;
      }
      activeSequences.push_back(command.argument);
      SequenceGuard guard{activeSequences};

      // parse and execute each command from the file until the game ends
      CommandInterpreter interpreter;
      string line;
      while (getline(file, line) && !gameOver) {
        Command next = interpreter.parse(line);
        if (next.type != CommandType::Invalid) executeCommand(next);
      }

      // commands in the file may change the active player or restart the game
      updateView();
      return;
    }

    case CommandType::Restart:
      restart();
      return;

    case CommandType::Invalid:
      cerr << "Invalid command\n";
      break;
  }

  // handle a drop caused by movement, such as a downward move reaching the bottom
  if (forcedDrop) {
    handleDrop(*forcedDrop);
    return;
  }

  if (p.hasLost()) gameOver = true;
  updateHighScore(p.getScore());
  updateView();
}

// checks whether a command can be executed before passing it to execute
void Game::executeCommand(const Command &command) {
  // restart is allowed even after the game has ended
  if (command.type == CommandType::Restart) {
    restart();
    return;
  }

  if (gameOver) {
    cout << "Game over. Enter restart to play again.\n";
    return;
  }

  execute(command);
}
