module programoptions;

import <string>;
import <sstream>;

using namespace std;

// reads and validates the command-line arguments
bool parseArguments(
    int argc,
    char *argv[],
    ProgramOptions &options,
    string &error
) {
    // start at 1 because argv[0] contains the program name
    for (int i = 1; i < argc; ++i) {
        string argument = argv[i];

        // enable text-only mode when the -text option is provided
        if (argument == "-text") {
            options.textOnly = true;

        // enable window keyboard controls when requested
        } else if (argument == "-keyboard") {
            options.keyboardEnabled = true;

        // read and validate the random number generator seed
        } else if (argument == "-seed") {
            if (i + 1 >= argc) {
                error = "Missing value for -seed";
                return false;
            }

            string value = argv[++i];

            // read the seed as an integer from the supplied string
            istringstream seedInput{value};
            string extra;

            // reject invalid numbers and extra characters after the number
            if (!(seedInput >> options.seed) || (seedInput >> extra)) {
                error = "Invalid seed value";
                return false;
            }

            options.hasSeed = true;

        // read and validate the game's starting level
        } else if (argument == "-startlevel") {
            if (i + 1 >= argc) {
                error = "Missing value for -startlevel";
                return false;
            }

            string value = argv[++i];

            // read the starting level as an integer
            istringstream levelInput{value};
            string extra;

            // reject invalid numbers and extra characters after the number
            if (!(levelInput >> options.startLevel) || (levelInput >> extra)) {
                error = "Invalid start level";
                return false;
            }

            // the game supports levels from 0 through 4
            if (options.startLevel < 0 || options.startLevel > 4) {
                error = "Start level must be between 0 and 4";
                return false;
            }

        // store the filename used for player 1's block sequence
        } else if (argument == "-scriptfile1") {
            if (i + 1 >= argc) {
                error = "Missing filename for -scriptfile1";
                return false;
            }

            options.scriptFile1 = argv[++i];

        // store the filename used for player 2's block sequence
        } else if (argument == "-scriptfile2") {
            if (i + 1 >= argc) {
                error = "Missing filename for -scriptfile2";
                return false;
            }

            options.scriptFile2 = argv[++i];

        // reject any option that is not recognized
        } else {
            error = "Unknown argument: " + argument;
            return false;
        }
    }

    if (options.textOnly && options.keyboardEnabled) {
        error = "-keyboard requires the graphics window and cannot be used with -text";
        return false;
    }

    // all supplied arguments passed validation
    return true;
}
