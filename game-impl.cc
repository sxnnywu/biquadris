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
import <iostream>;
import <memory>;
import <optional>;
import <string>;

using namespace std;

namespace {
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
}  // namespace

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
  }
  updateView(notify);
}

void Game::handleDrop(const DropResult &result, bool notify) {
  if (result.rowsCleared >= 2) {
    cout << "Special action (blind, heavy, force, or none): ";
    string action;
    if (getline(cin >> ws, action)) {
      if (action == "blind")
        players[1 - activePlayer]->applyEffect(make_unique<Blind>());
      else if (action == "heavy")
        players[1 - activePlayer]->applyEffect(make_unique<Heavy>());
      else if (action == "force") {
        cout << "Block type (I, J, L, O, S, Z, T): ";
        string type;
        if (getline(cin >> ws, type) && type.size() == 1 &&
            string{"IJLOSZT"}.find(type[0]) != string::npos) {
          players[1 - activePlayer]->replaceCurrent(toBlockType(type[0]));
        }
      }
    }
  }
  finishTurn(notify);
}

int Game::getHighScore() const { return highScore; }
int Game::getActivePlayer() const { return activePlayer + 1; }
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
  gameOver = false;
  updateView();
}

void Game::execute(const Command &command) {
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
        // handle scoring, special actions, and turn switching
        // without redrawing after each
        handleDrop(result, false);
      }
      // redraw one time after the entire command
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
      p.useSequence(command.argument);
      break;
    case CommandType::Random:
      p.useRandom();
      break;
    case CommandType::ReplaceBlock:
      p.replaceCurrent(toBlockType(command.blockType));
      break;
    case CommandType::Sequence: {
      ifstream file{command.argument};
      if (!file) {
        cerr << "Could not open command sequence: " << command.argument << '\n';
        break;
      }
      CommandInterpreter interpreter;
      string line;
      while (getline(file, line) && !gameOver) {
        Command next = interpreter.parse(line);
        if (next.type != CommandType::Invalid) executeCommand(next);
      }
      break;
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
