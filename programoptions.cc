export module programoptions;

import <string>;

// stores the configuration values read from command-line arguments
export struct ProgramOptions {
    // determines whether the game runs without the graphical display
    bool textOnly = false;

    // enables keyboard shortcuts and command entry in the graphical window
    bool keyboardEnabled = false;

    // stores the random seed and whether the user provided one
    bool hasSeed = false;
    int seed = 0;

    // determines the level at which the game starts
    int startLevel = 0;

    // stores the block sequence files for each player
    // these default files are used when no filenames are provided
    std::string scriptFile1 = "sequence1.txt";
    std::string scriptFile2 = "sequence2.txt";
};

// reads the command-line arguments and stores their values in ProgramOptions
// returns false and provides an error message if an argument is invalid
export bool parseArguments(
    int argc,
    char *argv[],
    ProgramOptions &options,
    std::string &error
);
