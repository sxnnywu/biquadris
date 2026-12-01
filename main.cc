import programoptions;
import commandinterpreter;
import game;
import textdisplay;
import <iostream>;
import <string>;

using namespace std;

int main(int argc, char *argv[]) {
    ProgramOptions options;
    string error;

    if (!parseArguments(argc, argv, options, error)) {
        cerr << "Error: " << error << '\n';

        cerr << "Usage: ./biquadris [-text] [-seed xxx] "
             << "[-scriptfile1 xxx] [-scriptfile2 xxx] "
             << "[-startlevel n]\n";

        return 1;
    }

    Game game{options.startLevel};

    TextDisplay display;
    game.attach(display);

    CommandInterpreter interpreter;

    string line;

    while (true) {
        cout << "> ";

        if (!getline(cin, line)) {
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

    cout << "\nInput ended. Exiting Biquadris.\n";

    return 0;
}
