#include <cerrno>
#include <poll.h>
#include <unistd.h>

import programoptions;
import commandinterpreter;
import game;
import textdisplay;
import graphicsdisplay;
import xwindow;

import <cstdlib>;
import <exception>;
import <iostream>;
import <memory>;
import <optional>;
import <stdexcept>;
import <string>;

using namespace std;

namespace {

CommandType shortcut(const WindowEvent &event) {
  switch (event.key) {
    case WindowKey::Left: return CommandType::Left;
    case WindowKey::Right: return CommandType::Right;
    case WindowKey::Down: return CommandType::Down;
    default: break;
  }
  if (event.repeated) return CommandType::Invalid;
  if (event.key == WindowKey::Up) return CommandType::Clockwise;
  if (event.key == WindowKey::Character) {
    switch (event.character) {
      case 'x': case 'X': return CommandType::Clockwise;
      case 'z': case 'Z': return CommandType::Counterclockwise;
      case ' ': return CommandType::Drop;
      case '+': return CommandType::LevelUp;
      case '-': return CommandType::LevelDown;
      default: break;
    }
  }
  return CommandType::Invalid;
}

struct InputEvent {
  string line;
  optional<WindowEvent> key;

  string specialReply() const {
    const auto first = line.find_first_not_of(" \t\r\f\v");
    return first == string::npos ? string{} : line.substr(first);
  }
};

class WindowInput {
  GraphicsDisplay &display;
  string terminalBuffer;
  bool stdinEnded = false;
  bool windowClosed = false;

  bool editing = false;
  string commandLine;
  string::size_type caret = 0;

  optional<InputEvent> nextEvent() {
    while (!windowClosed) {
      while (auto event = display.nextEvent()) {
        switch (event->type) {
          case WindowEventType::Repaint:
            display.repaint();
            break;
          case WindowEventType::Close:
            windowClosed = true;
            return nullopt;
          case WindowEventType::Key:
            return InputEvent{"", *event};
        }
      }

      const auto newline = terminalBuffer.find('\n');
      if (newline != string::npos) {
        string line = terminalBuffer.substr(0, newline);
        terminalBuffer.erase(0, newline + 1);
        return InputEvent{line, nullopt};
      }
      if (stdinEnded) {
        if (!terminalBuffer.empty()) {
          string line;
          line.swap(terminalBuffer);
          return InputEvent{line, nullopt};
        }
        return nullopt;
      }

      pollfd ready[] = {{display.connectionFd(), POLLIN, 0},
                        {STDIN_FILENO, POLLIN, 0}};
      if (poll(ready, 2, -1) < 0) {
        if (errno == EINTR) continue;
        throw runtime_error{"Could not wait for game input"};
      }
      if (ready[0].revents & (POLLHUP | POLLERR | POLLNVAL)) {
        windowClosed = true;
        return nullopt;
      }
      if (ready[1].revents) {
        char bytes[1024];
        const auto count = read(STDIN_FILENO, bytes, sizeof bytes);
        if (count < 0) {
          if (errno == EINTR || errno == EAGAIN) continue;
          throw runtime_error{"Could not read terminal input"};
        }
        if (count == 0) {
          stdinEnded = true;
        } else {
          terminalBuffer.append(bytes, count);
        }
      }
    }
    return nullopt;
  }

  void restorePrompt() {
    if (editing) {
      display.setInputPrompt("> " + commandLine, caret + 2);
    } else {
      display.setInputPrompt();
    }
  }

  void edit(const WindowEvent &event) {
    switch (event.key) {
      case WindowKey::Character:
        if (event.character != '\0') {
          commandLine.insert(caret, 1, event.character);
          ++caret;
        }
        break;
      case WindowKey::Left:
        if (caret > 0) --caret;
        break;
      case WindowKey::Right:
        if (caret < commandLine.size()) ++caret;
        break;
      case WindowKey::Home:
        caret = 0;
        break;
      case WindowKey::End:
        caret = commandLine.size();
        break;
      case WindowKey::Backspace:
        if (caret > 0) commandLine.erase(--caret, 1);
        break;
      case WindowKey::Delete:
        commandLine.erase(caret, 1);
        break;
      default:
        break;
    }
    restorePrompt();
  }

  SpecialAction selectSpecialAction() {
    int selected = 0;
    while (true) {
      string menu = "Special: ";
      const string labels[] = {"1 Blind", "2 Heavy", "3 Force"};
      for (int i = 0; i < 3; ++i) {
        menu += (i == selected) ? "[" + labels[i] + "]  " : labels[i] + "  ";
      }
      display.setInputPrompt(menu + "Enter: choose   Esc: skip");

      const auto event = nextEvent();
      if (!event) return {};
      if (!event->key) {
        const string reply = event->specialReply();
        if (reply.empty()) continue;
        if (reply == "blind") return {SpecialActionType::Blind};
        if (reply == "heavy") return {SpecialActionType::Heavy};
        if (reply == "force") return {SpecialActionType::Force};
        return {};
      }

      const WindowEvent &key = *event->key;
      if (key.repeated) continue;
      if (key.key == WindowKey::Escape) return {};
      if (key.key == WindowKey::Left) {
        selected = (selected + 2) % 3;
        continue;
      }
      if (key.key == WindowKey::Right) {
        selected = (selected + 1) % 3;
        continue;
      }
      if (key.key == WindowKey::Character && key.character >= '1' &&
          key.character <= '3') {
        selected = key.character - '1';
      } else if (key.key != WindowKey::Enter) {
        continue;
      }

      constexpr SpecialActionType types[] = {SpecialActionType::Blind,
                                             SpecialActionType::Heavy,
                                             SpecialActionType::Force};
      return {types[selected]};
    }
  }

  char selectForcePiece() {
    cout << "Block type (I, J, L, O, S, Z, T): " << flush;
    display.setInputPrompt("Force: press I, J, L, O, S, Z, or T   Esc: skip");
    while (auto event = nextEvent()) {
      if (!event->key) {
        const string reply = event->specialReply();
        if (reply.empty()) continue;
        return reply.size() == 1 ? reply.front() : '\0';
      }
      const WindowEvent &key = *event->key;
      if (key.repeated) continue;
      if (key.key == WindowKey::Escape) return '\0';
      if (key.key != WindowKey::Character) continue;
      char piece = key.character;
      if (piece >= 'a' && piece <= 'z') piece -= 'a' - 'A';
      if (piece != '\0' && string{"IJLOSZT"}.find(piece) != string::npos) {
        return piece;
      }
    }
    return '\0';
  }

 public:
  explicit WindowInput(GraphicsDisplay &display) : display{display} {}
  bool isWindowClosed() const { return windowClosed; }

  optional<Command> nextCommand(const CommandInterpreter &interpreter) {
    cout << "> " << flush;
    while (auto event = nextEvent()) {
      if (!event->key) {
        const Command command = interpreter.parse(event->line);
        if (command.type != CommandType::Invalid) return command;
        cout << "Invalid command\n> " << flush;
        continue;
      }

      const WindowEvent &key = *event->key;
      if (editing) {
        if (key.key == WindowKey::Enter && !key.repeated) {
          const Command command = interpreter.parse(commandLine);
          editing = false;
          restorePrompt();
          if (command.type != CommandType::Invalid) return command;
          display.setInputPrompt("Invalid command. Press / to try again.");
        } else if (key.key == WindowKey::Escape && !key.repeated) {
          editing = false;
          restorePrompt();
        } else {
          edit(key);
        }
      } else if (!key.repeated && key.key == WindowKey::Character &&
                 key.character == '/') {
        editing = true;
        commandLine.clear();
        caret = 0;
        restorePrompt();
      } else {
        Command command;
        command.type = shortcut(key);
        if (command.type != CommandType::Invalid) {
          restorePrompt();
          return command;
        }
      }
    }
    return nullopt;
  }

  SpecialAction chooseSpecialAction() {
    cout << "Special action (blind, heavy, force, or none): " << flush;
    SpecialAction action = selectSpecialAction();
    if (action.type == SpecialActionType::Force) action.blockType = selectForcePiece();
    if (!windowClosed) restorePrompt();
    return action;
  }
};

void playInWindow(Game &game, GraphicsDisplay &graphics,
                  const CommandInterpreter &interpreter) {
  WindowInput input{graphics};
  game.setSpecialActionChooser([&] {
    const SpecialAction action = input.chooseSpecialAction();
    if (input.isWindowClosed()) game.endGame();
    return action;
  });
  while (auto command = input.nextCommand(interpreter)) {
    game.executeCommand(*command);
  }
  game.setSpecialActionChooser({});
}

void playInTerminal(Game &game, const CommandInterpreter &interpreter) {
  string line;
  while (true) {
    cout << "> ";
    if (!getline(cin, line)) return;
    const Command command = interpreter.parse(line);
    if (command.type == CommandType::Invalid) {
      cout << "Invalid command\n";
    } else {
      game.executeCommand(command);
    }
  }
}

}  // namespace

int main(int argc, char *argv[]) {
  ProgramOptions options;
  string error;

  if (!parseArguments(argc, argv, options, error)) {
    cerr << "Error: " << error << '\n';
    cerr << "Usage: ./biquadris [-text] [-seed n] [-scriptfile1 file] "
         << "[-scriptfile2 file] [-startlevel n]\n";
    return 1;
  }
  // make sure both sequence filenames are valid
  if (options.scriptFile1.empty() || options.scriptFile2.empty()) {
    cerr << "Sequence filenames cannot be empty.\n";
    return 1;
  }

  srand(options.hasSeed ? options.seed : 1);

  try {
    Game game{options.startLevel, options.scriptFile1, options.scriptFile2};
    TextDisplay display{cout};
    game.attach(display);

    CommandInterpreter interpreter;
    if (options.textOnly) {
      playInTerminal(game, interpreter);
    } else {
      GraphicsDisplay graphics;
      game.attach(graphics);
      playInWindow(game, graphics, interpreter);
      game.detach(graphics);
    }
    game.endGame();
    game.detach(display);
  } catch (const exception &e) {
    cerr << "Error: " << e.what() << '\n';
    return 1;
  }

  cout << "Thank you for playing Biquadris!\n";
  return 0;
}
