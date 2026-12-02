export module programoptions;
import <string>;

export struct ProgramOptions {
    bool textOnly = false;

    bool hasSeed = false;
    int seed = 0;

    int startLevel = 0;

    std::string scriptFile1;
    std::string scriptFile2;
};

export bool parseArguments(
    int argc,
    char *argv[],
    ProgramOptions &options,
    std::string &error
);
