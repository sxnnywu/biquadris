export module programoptions;
import <string>;

export struct ProgramOptions {
    bool textOnly = false;

    bool hasSeed = false;
    int seed = 0;

    int startLevel = 0;

    // default sequence files used unless overridden
    std::string scriptFile1 = "sequence1.txt";
    std::string scriptFile2 = "sequence2.txt";
};

export bool parseArguments(
    int argc,
    char *argv[],
    ProgramOptions &options,
    std::string &error
);
