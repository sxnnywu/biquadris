#include <poll.h>
#include <unistd.h>

#include <cerrno>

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
import <string_view>;
import <array>;

using namespace std;

namespace {

CommandType shortcut(const WindowEvent &event) {
  switch (event.key) {
    case WindowKey::Left:
      return CommandType::Left;
    case WindowKey::Right:
      return CommandType::Right;
    case WindowKey::Down:
      return CommandType::Down;
    default:
      break;
  }
  if (event.repeated) return CommandType::Invalid;
  if (event.key == WindowKey::Up) return CommandType::Clockwise;
  if (event.key == WindowKey::Character) {
    switch (event.character) {
      case 'x':
      case 'X':
        return CommandType::Clockwise;
      case 'z':
      case 'Z':
        return CommandType::Counterclockwise;
      case ' ':
        return CommandType::Drop;
      case '+':
        return CommandType::LevelUp;
      case '-':
        return CommandType::LevelDown;
      default:
        break;
    }
  }
  return CommandType::Invalid;
}

struct InputEvent {
  string line;
  optional<WindowEvent> key;

  bool hasText() const {
    return line.find_first_not_of(" \t\r\f\v") != string::npos;
  }
};

struct CommandEntry {
  string line;
  string::size_type caret = 0;
};

bool opensCommandPrompt(const WindowEvent &key) {
  return !key.repeated && key.key == WindowKey::Character &&
         key.character == '/';
}

class WindowInput {
  GraphicsDisplay &display;
  bool keyboardEnabled;
  array<bool, 3> repeatAllowed{};
  string terminalBuffer;
  bool stdinEnded = false;
  bool windowClosed = false;

  optional<CommandEntry> commandEntry;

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
            if (keyboardEnabled) return InputEvent{"", *event};
            break;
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

  void showEntry(const CommandEntry &entry) {
    display.setInputPrompt("> " + entry.line, entry.caret + 2);
  }

  void restorePrompt() {
    if (commandEntry) {
      showEntry(*commandEntry);
    } else {
      display.setInputPrompt();
    }
  }

  void edit(CommandEntry &entry, const WindowEvent &event) {
    auto &line = entry.line;
    auto &caret = entry.caret;
    switch (event.key) {
      case WindowKey::Character:
        if (event.character != '\0') {
          line.insert(caret, 1, event.character);
          ++caret;
        }
        break;
      case WindowKey::Left:
        if (caret > 0) --caret;
        break;
      case WindowKey::Right:
        if (caret < line.size()) ++caret;
        break;
      case WindowKey::Home:
        caret = 0;
        break;
      case WindowKey::End:
        caret = line.size();
        break;
      case WindowKey::Backspace:
        if (caret > 0) line.erase(--caret, 1);
        break;
      case WindowKey::Delete:
        line.erase(caret, 1);
        break;
      default:
        break;
    }
    showEntry(entry);
  }

  SpecialAction selectSpecialAction() {
    int selected = 0;
    optional<CommandEntry> entry;
    while (true) {
      if (keyboardEnabled && !entry) {
        string menu = "Special: ";
        const string labels[] = {"1 Blind", "2 Heavy", "3 Force"};
        for (int i = 0; i < 3; ++i) {
          menu += (i == selected) ? "[" + labels[i] + "]  " : labels[i] + "  ";
        }
        display.setInputPrompt(menu + "Enter: choose   /: type   Esc: skip");
      }

      const auto event = nextEvent();
      if (!event) return {};
      if (!event->key) {
        if (!event->hasText()) continue;
        return parseSpecialAction(event->line);
      }

      const WindowEvent &key = *event->key;
      if (entry) {
        if (key.key == WindowKey::Enter && !key.repeated) {
          return parseSpecialAction(entry->line);
        }
        if (key.key == WindowKey::Escape && !key.repeated) {
          entry.reset();
        } else {
          edit(*entry, key);
        }
        continue;
      }
      if (key.repeated) continue;
      if (key.key == WindowKey::Escape) return {};
      if (opensCommandPrompt(key)) {
        showEntry(entry.emplace());
        continue;
      }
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
    if (keyboardEnabled) {
      display.setInputPrompt("Force: press I, J, L, O, S, Z, or T   Esc: skip");
    }
    while (auto event = nextEvent()) {
      if (!event->key) {
        if (!event->hasText()) continue;
        return parseForcePiece(event->line);
      }
      const WindowEvent &key = *event->key;
      if (key.repeated) continue;
      if (key.key == WindowKey::Escape) return '\0';
      if (key.key != WindowKey::Character) continue;
      const char piece = parseForcePiece(string_view{&key.character, 1});
      if (piece != '\0') return piece;
    }
    return '\0';
  }

 public:
  WindowInput(GraphicsDisplay &display, bool keyboardEnabled)
      : display{display}, keyboardEnabled{keyboardEnabled} {}
  void resetRepeats() { repeatAllowed.fill(false); }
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

      if (commandEntry) {
        if (key.key == WindowKey::Enter && !key.repeated) {
          const Command command = interpreter.parse(commandEntry->line);

          commandEntry.reset();
          restorePrompt();

          if (command.type != CommandType::Invalid) return command;

          display.setInputPrompt("Invalid command. Press / to try again.");

        } else if (key.key == WindowKey::Escape && !key.repeated) {
          commandEntry.reset();
          restorePrompt();

        } else {
          edit(*commandEntry, key);
        }

      } else if (opensCommandPrompt(key)) {
        resetRepeats();
        showEntry(commandEntry.emplace());

      } else {
        Command command;
        command.type = shortcut(key);

        // identify which movement key was pressed
        int movement = -1;

        if (key.key == WindowKey::Left) movement = 0;
        if (key.key == WindowKey::Right) movement = 1;
        if (key.key == WindowKey::Down) movement = 2;

        // only repeat movement keys freshly pressed in this turn
        if (movement >= 0) {
          if (key.repeated && !repeatAllowed[movement]) continue;

          if (!key.repeated) {
            repeatAllowed[movement] = true;
          }
        }

        if (command.type != CommandType::Invalid) {
          restorePrompt();
          return command;
        }
      }
    }

    return nullopt;
  }

  SpecialAction chooseSpecialAction() {
    resetRepeats();
    cout << "Special action (blind, heavy, force [piece], or none): " << flush;
    SpecialAction action = selectSpecialAction();
    if (action.type == SpecialActionType::Force && action.blockType == '\0') {
      action.blockType = selectForcePiece();
    }
    if (keyboardEnabled && !windowClosed) restorePrompt();
    return action;
  }
};

void playInWindow(Game &game, GraphicsDisplay &graphics,
                  const CommandInterpreter &interpreter, bool keyboardEnabled) {
  WindowInput input{graphics, keyboardEnabled};

  game.setSpecialActionChooser([&] {
    const SpecialAction action = input.chooseSpecialAction();

    if (input.isWindowClosed()) game.endGame();

    return action;
  });

  while (auto command = input.nextCommand(interpreter)) {
    const auto before = game.getTurnVersion();

    game.executeCommand(*command);

    // reset held movement permissions whenever a turn ends
    if (before != game.getTurnVersion()) {
      input.resetRepeats();
    }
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
    cerr << "Usage: ./biquadris [-text | -keyboard] [-seed n] [-scriptfile1 file] "
         << "[-scriptfile2 file] [-startlevel n]\n";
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
      GraphicsDisplay graphics{options.keyboardEnabled};
      game.attach(graphics);
      playInWindow(game, graphics, interpreter, options.keyboardEnabled);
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
