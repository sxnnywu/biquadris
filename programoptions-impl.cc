module programoptions;
import <string>;

using namespace std;

// reads and validates the command-line arguments
bool parseArguments(
    int argc,
    char *argv[],
    ProgramOptions &options,
    string &error
) {
    for (int i = 1; i < argc; ++i) {
        string argument = argv[i];

        if (argument == "-text") {
            options.textOnly = true;
        } else if (argument == "-keyboard") {
            options.keyboardEnabled = true;
        } else if (argument == "-seed") {
            if (i + 1 >= argc) {
                error = "Missing value for -seed";
                return false;
            }

            string value = argv[++i];

            try {
                size_t position = 0;
                options.seed = stoi(value, &position);

                if (position != value.length()) {
                    error = "Invalid seed value";
                    return false;
                }
            } catch (...) {
                error = "Invalid seed value";
                return false;
            }

            options.hasSeed = true;
        } else if (argument == "-startlevel") {
            if (i + 1 >= argc) {
                error = "Missing value for -startlevel";
                return false;
            }

            string value = argv[++i];

            try {
                size_t position = 0;
                options.startLevel = stoi(value, &position);

                if (position != value.length() ||
                    options.startLevel < 0 ||
                    options.startLevel > 4) {
                    error = "Start level must be between 0 and 4";
                    return false;
                }
            } catch (...) {
                error = "Invalid start level";
                return false;
            }
        } else if (argument == "-scriptfile1") {
            if (i + 1 >= argc) {
                error = "Missing filename for -scriptfile1";
                return false;
            }

            options.scriptFile1 = argv[++i];
        } else if (argument == "-scriptfile2") {
            if (i + 1 >= argc) {
                error = "Missing filename for -scriptfile2";
                return false;
            }

            options.scriptFile2 = argv[++i];
        } else {
            error = "Unknown argument: " + argument;
            return false;
        }
    }

    if (options.textOnly && options.keyboardEnabled) {
        error = "-keyboard requires the graphics window and cannot be used with -text";
        return false;
    }

    return true;
}
