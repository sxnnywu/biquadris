export module commandinterpreter;

import <string>;
import <map>;

export enum class CommandType {
    Left,
    Right,
    Down,
    Clockwise,
    Counterclockwise,
    Drop,
    LevelUp,
    LevelDown,
    NoRandom,
    Random,
    Sequence,
    ReplaceBlock,
    Restart,
    Invalid
};

export struct CommandInfo {
    enum class Multiplier { Repeat, Ignore, Reject };

    CommandType type;
    bool needsArgument;
    Multiplier multiplier;
};

export struct Command {
    CommandType type = CommandType::Invalid;
    int multiplier = 1;
    char blockType = '\0';
    std::string argument;
};

export class CommandInterpreter {
    std::map<std::string, CommandInfo> commands;

public:
    CommandInterpreter();
    Command parse(const std::string &line) const;
};
