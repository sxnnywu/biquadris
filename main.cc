import programoptions;
import commandinterpreter;
import game;
import textdisplay;
import graphicsdisplay;

import <cstdlib>;
import <exception>;
import <iostream>;
import <string>;
import <memory>;

using namespace std;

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
    Game game{options.startLevel, options.scriptFile1,
              options.scriptFile2};

    // always create and attach the text display
    TextDisplay display{cout};
    game.attach(display);

    // only create the graphics display if text mode isnt enabled
    unique_ptr<GraphicsDisplay> graphics;

    if (!options.textOnly) {
      graphics = make_unique<GraphicsDisplay>();
      game.attach(*graphics);
    }

    CommandInterpreter interpreter;
    string line;

    // keep accepting commands after game over to allow restarting
    while (true) {
      cout << "> ";

      if (!getline(cin, line)) {
        game.endGame();
        break;
      }

      Command command = interpreter.parse(line);

      if (command.type == CommandType::Invalid) {
        cout << "Invalid command\n";
        continue;
      }

      game.executeCommand(command);
    }

    // detach both observers before destroying them
    if (graphics) {
      game.detach(*graphics);
    }

    game.detach(display);

  } catch (const exception &e) {
    cerr << "Error: " << e.what() << '\n';
    return 1;
  }

  cout << "Thank you for playing Biquadris!\n";
  return 0;
}
