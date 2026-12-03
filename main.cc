#include <cerrno>
#include <poll.h>
#include <unistd.h>

import programoptions;
import commandinterpreter;
import game;
import textdisplay;
import graphicsdisplay;
import xwindow;

import <array>;
import <cstdlib>;
import <exception>;
import <iostream>;
import <memory>;
import <optional>;
import <stdexcept>;
import <string>;

using namespace std;

// input helpers used by the main game loop
namespace {

// converts a keyboard event into the corresponding game command
CommandType shortcut(const WindowEvent &event) {
  switch (event.key) {
    case WindowKey::Left: return CommandType::Left;
    case WindowKey::Right: return CommandType::Right;
    case WindowKey::Down: return CommandType::Down;
    default: break;
  }

  // ignore repeated key events for commands that should only happen once
  if (event.repeated) return CommandType::Invalid;

  if (event.key == WindowKey::Up) return CommandType::Clockwise;

  // map character keys to their corresponding game commands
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

// stores either a line of terminal input or a keyboard event from the window
struct InputEvent {
  string line;
  optional<WindowEvent> key;

  // checks whether a terminal input line contains non-whitespace characters
  bool hasText() const {
    return line.find_first_not_of(" \t\r\f\v") != string::npos;
  }
};

// stores the text currently being entered and the cursor position
struct CommandEntry {
  string line;
  string::size_type caret = 0;
};

// checks whether the user pressed / to open the command-entry prompt
bool opensCommandPrompt(const WindowEvent &key) {
  return !key.repeated && key.key == WindowKey::Character && key.character == '/';
}

// handles input from both the terminal and the graphics window
class WindowInput {
  GraphicsDisplay &display;
  bool keyboardEnabled;
  array<bool, 3> repeatAllowed{};
  string terminalBuffer;
  bool stdinEnded = false;
  bool windowClosed = false;

  // stores the command currently being edited, if one is open
  optional<CommandEntry> commandEntry;

  // waits for and returns the next terminal or window event
  optional<InputEvent> nextEvent() {
    while (!windowClosed) {
      // process any window events that are already available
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

      // return a complete terminal line if one is available in the buffer
      const auto newline = terminalBuffer.find('\n');
      if (newline != string::npos) {
        string line = terminalBuffer.substr(0, newline);
        terminalBuffer.erase(0, newline + 1);
        return InputEvent{line, nullopt};
      }

      // handle the end of terminal input
      if (stdinEnded) {
        if (!terminalBuffer.empty()) {
          string line;
          line.swap(terminalBuffer);
          return InputEvent{line, nullopt};
        }
        return nullopt;
      }

      // wait until either the graphics window or terminal has input available
      pollfd ready[] = {{display.connectionFd(), POLLIN, 0},
                        {STDIN_FILENO, POLLIN, 0}};
      if (poll(ready, 2, -1) < 0) {
        if (errno == EINTR) continue;
        throw runtime_error{"Could not wait for game input"};
      }

      // stop listening if the graphics connection has closed or failed
      if (ready[0].revents & (POLLHUP | POLLERR | POLLNVAL)) {
        windowClosed = true;
        return nullopt;
      }

      // read available terminal input and add it to the buffer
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

  // displays the current command and places the cursor at the correct position
  void showEntry(const CommandEntry &entry) {
    display.setInputPrompt("> " + entry.line, entry.caret + 2);
  }

  // restores the command-entry prompt or clears it if no command is being edited
  void restorePrompt() {
    if (commandEntry) {
      showEntry(*commandEntry);
    } else {
      display.setInputPrompt();
    }
  }

  // updates the command text and cursor position in response to a key press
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

  // displays the special-action menu and returns the selected action
  SpecialAction selectSpecialAction() {
    int selected = 0;
    optional<CommandEntry> entry;

    while (true) {
      // show the menu when window controls are enabled and the user is not typing a custom action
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

      // allow a special action to be entered as a text command
      if (!event->key) {
        if (!event->hasText()) continue;
        return parseSpecialAction(event->line);
      }

      const WindowEvent &key = *event->key;

      // handle keyboard input when the user is typing a custom action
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

      // open a text-entry prompt for a custom special action
      if (opensCommandPrompt(key)) {
        showEntry(entry.emplace());
        continue;
      }

      // move the selection through the available actions
      if (key.key == WindowKey::Left) {
        selected = (selected + 2) % 3;
        continue;
      }
      if (key.key == WindowKey::Right) {
        selected = (selected + 1) % 3;
        continue;
      }

      // allow the user to select an action using the number keys
      if (key.key == WindowKey::Character && key.character >= '1' &&
          key.character <= '3') {
        selected = key.character - '1';
      } else if (key.key != WindowKey::Enter) {
        continue;
      }

      // convert the selected menu position into a special-action type
      constexpr SpecialActionType types[] = {SpecialActionType::Blind,
                                             SpecialActionType::Heavy,
                                             SpecialActionType::Force};
      return {types[selected]};
    }
  }

  // asks the user to choose a block type for the Force special action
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

      const char piece = parseForcePiece(string{key.character});
      if (piece != '\0') return piece;
    }

    return '\0';
  }

 public:
  // connects this input handler to the graphics display
  WindowInput(GraphicsDisplay &display, bool keyboardEnabled)
      : display{display}, keyboardEnabled{keyboardEnabled} {}

  void resetRepeats() { repeatAllowed.fill(false); }

  // reports whether the graphics window has been closed
  bool isWindowClosed() const { return windowClosed; }

  // waits for the next valid game command from the user
  optional<Command> nextCommand(const CommandInterpreter &interpreter) {
    cout << "> " << flush;

    while (auto event = nextEvent()) {
      // parse commands entered directly through the terminal
      if (!event->key) {
        const Command command = interpreter.parse(event->line);
        if (command.type != CommandType::Invalid) return command;
        cout << "Invalid command\n> " << flush;
        continue;
      }

      const WindowEvent &key = *event->key;

      // handle keyboard input while the command-entry prompt is open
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
        // open the prompt so the user can type a full command
        resetRepeats();
        showEntry(commandEntry.emplace());
      } else {
        // convert supported keyboard shortcuts into game commands
        Command command;
        command.type = shortcut(key);

        int movement = -1;
        if (key.key == WindowKey::Left) movement = 0;
        if (key.key == WindowKey::Right) movement = 1;
        if (key.key == WindowKey::Down) movement = 2;

        // only repeat movement keys pressed in this turn
        if (movement >= 0) {
          if (key.repeated && !repeatAllowed[movement]) continue;
          if (!key.repeated) repeatAllowed[movement] = true;
        }

        if (command.type != CommandType::Invalid) {
          restorePrompt();
          return command;
        }
      }
    }

    return nullopt;
  }

  // lets the user choose a special action and, if needed, a block type
  SpecialAction chooseSpecialAction() {
    resetRepeats();
    cout << "Special action (blind, heavy, force [piece], or none): " << flush;
    SpecialAction action = selectSpecialAction();

    // ask for a block type if Force was selected without one
    if (action.type == SpecialActionType::Force && action.blockType == '\0') {
      action.blockType = selectForcePiece();
    }

    if (keyboardEnabled && !windowClosed) restorePrompt();
    return action;
  }
};

// runs the game using terminal input and optional window keyboard controls
void playInWindow(Game &game, GraphicsDisplay &graphics,
                  const CommandInterpreter &interpreter, bool keyboardEnabled) {
  WindowInput input{graphics, keyboardEnabled};

  // provide the game with the function used to choose special actions
  game.setSpecialActionChooser([&] {
    const SpecialAction action = input.chooseSpecialAction();
    if (input.isWindowClosed()) game.endGame();
    return action;
  });

  // keep processing commands until input ends or the window closes
  while (auto command = input.nextCommand(interpreter)) {
    const auto before = game.getTurnVersion();
    game.executeCommand(*command);
    if (before != game.getTurnVersion()) input.resetRepeats();
  }

  // remove the special-action chooser when window-based play ends
  game.setSpecialActionChooser({});
}

// runs the game using terminal commands only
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

// parses program options, creates the game, and starts the selected display mode
int main(int argc, char *argv[]) {
  ProgramOptions options;
  string error;

  // stop startup and display usage information if the arguments are invalid
  if (!parseArguments(argc, argv, options, error)) {
    cerr << "Error: " << error << '\n';
    cerr << "Usage: ./biquadris [-text | -keyboard] [-seed n] [-scriptfile1 file] "
         << "[-scriptfile2 file] [-startlevel n]\n";
    return 1;
  }

  // initialize the random number generator using the provided seed or default seed
  srand(options.hasSeed ? options.seed : 1);

  try {
    // create the game and attach the text display as an observer
    Game game{options.startLevel, options.scriptFile1, options.scriptFile2};
    TextDisplay display{cout};
    game.attach(display);

    CommandInterpreter interpreter;

    // choose between terminal-only and graphical gameplay
    if (options.textOnly) {
      playInTerminal(game, interpreter);
    } else {
      GraphicsDisplay graphics{options.keyboardEnabled};
      game.attach(graphics);
      playInWindow(game, graphics, interpreter, options.keyboardEnabled);
      game.detach(graphics);
    }

    // end the game and detach the remaining observer
    game.endGame();
    game.detach(display);
  } catch (const exception &e) {
    // report errors that occur while creating or running the game
    cerr << "Error: " << e.what() << '\n';
    return 1;
  }

  cout << "Thank you for playing Biquadris!\n";
  return 0;
}
