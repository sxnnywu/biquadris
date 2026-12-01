import programoptions;
import commandinterpreter;
import game;
import textdisplay;

import <cstdlib>;
import <exception>;
import <iostream>;
import <string>;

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
    if (options.scriptFile1.empty() || options.scriptFile2.empty()) {
        cerr << "Please provide both -scriptfile1 and -scriptfile2.\n";
        return 1;
    }
    srand(options.hasSeed ? options.seed : 1);

    try {
        Game game{options.startLevel, options.scriptFile1, options.scriptFile2};
        TextDisplay display{cout};
        game.attach(display);
        CommandInterpreter interpreter;
        string line;
        while (!game.isGameOver()) {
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
        game.detach(display);
    } catch (const exception &e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    cout << "Thank you for playing Biquadris!\n";
    return 0;
}

