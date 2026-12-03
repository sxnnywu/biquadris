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
import <string_view>;
import <utility>;
import <vector>;

using namespace std;

namespace {
// removes the active file when this sequence finishes
struct SequenceGuard {
  vector<string> &active;
  ~SequenceGuard() { active.pop_back(); }
};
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
constexpr string_view whitespace = " \t\r\n\f\v";

string_view trimSpecialInput(string_view input) {
  const auto first = input.find_first_not_of(whitespace);
  if (first == string_view::npos) return {};
  return input.substr(first, input.find_last_not_of(whitespace) - first + 1);
}

SpecialAction readSpecialAction() {
  cout << "Special action (blind, heavy, force [piece], or none): ";
  string line;
  getline(cin >> ws, line);
  SpecialAction action = parseSpecialAction(line);
  if (action.type == SpecialActionType::Force && action.blockType == '\0') {
    cout << "Block type (I, J, L, O, S, Z, T): ";
    if (getline(cin >> ws, line)) action.blockType = parseForcePiece(line);
  }
  return action;
}
}  // namespace

char parseForcePiece(string_view input) {
  input = trimSpecialInput(input);
  if (input.size() != 1) return '\0';

  char piece = input.front();
  if (piece >= 'a' && piece <= 'z') piece -= 'a' - 'A';
  return string_view{"IJLOSZT"}.find(piece) == string_view::npos ? '\0' : piece;
}

SpecialAction parseSpecialAction(string_view input) {
  input = trimSpecialInput(input);
  if (input == "blind") return {SpecialActionType::Blind};
  if (input == "heavy") return {SpecialActionType::Heavy};
  if (input == "force") return {SpecialActionType::Force};

  const auto separation = input.find_first_of(whitespace);
  if (separation != string_view::npos &&
      input.substr(0, separation) == "force") {
    const char piece = parseForcePiece(input.substr(separation));
    if (piece != '\0') return {SpecialActionType::Force, piece};
  }
  return {};
}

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

void Game::attach(Observer &observer) {
  observers.push_back(&observer);
  observer.update(view);
}

void Game::detach(Observer &observer) {
  for (auto it = observers.begin(); it != observers.end(); ++it) {
    if (*it == &observer) {
      observers.erase(it);
      return;
    }
  }
}

void Game::redraw() {
  for (Observer *observer : observers) observer->update(view);
}

void Game::updateView(bool notify) {
  for (int i = 0; i < 2; ++i) {
    PlayerView &out = view.players[i];
    out.level = players[i]->getLevel();
    out.score = players[i]->getScore();
    out.lost = players[i]->hasLost();
    BoardView board = players[i]->getBoardView();
    for (int row = 0; row < 18; ++row) {
      for (int col = 0; col < 11; ++col) out.cells[row][col] = board[row][col];
    }
    auto next = players[i]->getNextBlockView();
    for (int row = 0; row < 4; ++row) {
      for (int col = 0; col < 4; ++col)
        out.nextBlock[row][col] = next[row][col];
    }
  }
  view.highScore = highScore;
  view.activePlayer = activePlayer;
  view.gameOver = gameOver;
  if (notify) {
    redraw();
  }
}

void Game::switchPlayer() {
  if (!gameOver) {
    activePlayer = 1 - activePlayer;
    turnVersion++;
    updateView();
  }
}

void Game::updateHighScore(int score) {
  if (score > highScore) highScore = score;
}

void Game::finishTurn(bool notify) {
  updateHighScore(players[activePlayer]->getScore());
  // checks whether either player has lost
  if (players[0]->hasLost() || players[1]->hasLost()) {
    gameOver = true;
  } else {
    activePlayer = 1 - activePlayer;
    turnVersion++;
  }
  updateView(notify);
}

void Game::setSpecialActionChooser(function<SpecialAction()> chooser) {
  chooseSpecialAction = std::move(chooser);
}

void Game::handleDrop(const DropResult &result, bool notify) {
  if (result.rowsCleared >= 2) {
    if (chooseSpecialAction) {
      updateHighScore(players[activePlayer]->getScore());
      updateView();
    }
    SpecialAction action =
        chooseSpecialAction ? chooseSpecialAction() : readSpecialAction();
    if (gameOver) return;

    Player &opponent = *players[1 - activePlayer];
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

int Game::getHighScore() const { return highScore; }
int Game::getActivePlayer() const { return activePlayer + 1; }
unsigned long long Game::getTurnVersion() const { return turnVersion; }
bool Game::isGameOver() const { return gameOver; }
void Game::endGame() {
  gameOver = true;
  updateView();
}

void Game::restart() {
  players[0] = make_unique<Player>(scriptFile1);
  players[1] = make_unique<Player>(scriptFile2);
  players[0]->changeLevel(startLevel);
  players[1]->changeLevel(startLevel);
  players[0]->beginGame();
  players[1]->beginGame();
  activePlayer = 0;
  turnVersion++;
  gameOver = false;
  view.commandError.clear();
  updateView();
}

void Game::execute(const Command &command) {
  view.commandError.clear();
  Player &p = *players[activePlayer];
  optional<DropResult> forcedDrop;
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
      // repeat drop for the requested number of times
      for (int i = 0; i < command.multiplier && !gameOver; i++) {
        DropResult result = players[activePlayer]->drop();
        // Defer redraws until the final drop or a special-action prompt.
        handleDrop(result, false);
      }
      // Redraw the final state after the entire command.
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
      ifstream file{command.argument};
      if (!file) {
        cerr << "Could not open command sequence: " << command.argument << '\n';
        break;
      }
      activeSequences.push_back(command.argument);
      SequenceGuard guard{activeSequences};
      CommandInterpreter interpreter;
      string line;
      while (getline(file, line) && !gameOver) {
        Command next = interpreter.parse(line);
        if (next.type != CommandType::Invalid) {
          executeCommand(next);
        }
      }
      // commands may switch players or replace them via restart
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
  if (forcedDrop) {
    handleDrop(*forcedDrop);
    return;
  }
  if (p.hasLost()) gameOver = true;
  updateHighScore(p.getScore());
  updateView();
}

void Game::executeCommand(const Command &command) {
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
