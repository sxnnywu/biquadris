module commandinterpreter;

import <string>;
import <map>;
import <cctype>;
import <sstream>;

using namespace std;

// helper functions used only by this implementation
namespace {
    // removes whitespace from the beginning and end of a string
    string trim(const string &str) {
        // keep track of the first and last characters in the string
        size_t start = 0;
        size_t end = str.length();

        // move the starting position forward past any whitespace
        while (start < end &&
               isspace(static_cast<unsigned char>(str[start]))) {
            ++start;
        }

        // move the ending position backwards past any whitespace
        while (end > start &&
               isspace(static_cast<unsigned char>(str[end - 1]))) {
            --end;
        }

        // return the part of the string without the surrounding whitespace
        return str.substr(start, end - start);
    }

    // checks whether a character represents one of the seven block types
    bool validBlock(char block) {
        return block == 'I' || block == 'J' ||
               block == 'L' || block == 'O' ||
               block == 'S' || block == 'Z' ||
               block == 'T';
    }
}

// register each supported command and its parsing rules
CommandInterpreter::CommandInterpreter() {
    // movement commands accept a multiplier to repeat the action
    commands["left"] = {CommandType::Left, false, CommandInfo::Multiplier::Repeat};
    commands["right"] = {CommandType::Right, false, CommandInfo::Multiplier::Repeat};
    commands["down"] = {CommandType::Down, false, CommandInfo::Multiplier::Repeat};

    // rotation commands also accept a multiplier
    commands["clockwise"] = {CommandType::Clockwise, false, CommandInfo::Multiplier::Repeat};
    commands["counterclockwise"] =
        {CommandType::Counterclockwise, false, CommandInfo::Multiplier::Repeat};

    // dropping can be repeated using a multiplier
    commands["drop"] = {CommandType::Drop, false, CommandInfo::Multiplier::Repeat};

    // level changes can also be repeated
    commands["levelup"] = {CommandType::LevelUp, false, CommandInfo::Multiplier::Repeat};
    commands["leveldown"] = {CommandType::LevelDown, false, CommandInfo::Multiplier::Repeat};
    commands["norandom"] = {CommandType::NoRandom, true, CommandInfo::Multiplier::Ignore};
    commands["random"] = {CommandType::Random, false, CommandInfo::Multiplier::Ignore};
    commands["sequence"] = {CommandType::Sequence, true, CommandInfo::Multiplier::Reject};
    commands["restart"] = {CommandType::Restart, false, CommandInfo::Multiplier::Ignore};
}

// parse a command line and reject invalid combinations
Command CommandInterpreter::parse(const string &line) const {
    // create a default command in case the input is invalid
    Command result;

    // remove extra whitespace before processing the input
    const string input = trim(line);

    // find the position where the command name begins
    size_t position = 0;

    // read all digits at the beginning of the input
    // these digits represent an optional multiplier
    while (position < input.length() &&
           isdigit(static_cast<unsigned char>(input[position]))) {
        ++position;
    }

    // a multiplier exists if at least one digit was found
    const bool hasMultiplier = position > 0;

    // remove the multiplier from the input to get the command and its argument
    const string command = trim(input.substr(position));

    // reject the input if no command was provided
    if (command.empty()) {
        return Command{};
    }

    // find the first space or tab to separate the command from its argument
    size_t end = command.find_first_of(" \t");

    // store the first word as the command name
    string word = command.substr(0, end);
    string argument;

    // store anything after the command name as its argument
    if (end != string::npos) {
        argument = trim(command.substr(end + 1));
    }

    // check whether the input is a single-letter block replacement command
    if (word.length() == 1 && validBlock(word[0])) {
        // block replacement commands cannot have arguments or multipliers
        if (!argument.empty() || hasMultiplier) {
            return Command{};
        }

        // store the replacement block type and return the command
        result.type = CommandType::ReplaceBlock;
        result.blockType = word[0];
        return result;
    }

    // convert the command name to lowercase so matching is case-insensitive
    for (char &ch : word) {
        ch = static_cast<char>(
            tolower(static_cast<unsigned char>(ch))
        );
    }

    // look for an exact match in the registered commands
    auto found = commands.find(word);

    // start with invalid command information until a match is found
    CommandInfo info{CommandType::Invalid, false, CommandInfo::Multiplier::Reject};

    if (found != commands.end()) {
        // use the information stored for an exact command match
        info = found->second;
    } else {
        // no exact match was found, so check whether the input is a shortcut
        int matches = 0;

        // compare the input with the beginning of every registered command
        for (const auto &entry : commands) {
            // check that the input is not longer than the registered command
            // and that it matches the beginning of that command
            if (word.length() <= entry.first.length() &&
                entry.first.substr(0, word.length()) == word) {
                info = entry.second;
                ++matches;
            }
        }

        // reject shortcuts that match no commands or more than one command
        if (matches != 1) {
            return Command{};
        }
    }

    // check whether the command allows a multiplier
    if (hasMultiplier) {
        // reject the input if this command does not allow multipliers
        if (info.multiplier == CommandInfo::Multiplier::Reject) {
            return Command{};
        }

        // convert the multiplier into an integer for commands that repeat
        if (info.multiplier == CommandInfo::Multiplier::Repeat) {
            // read the digits at the beginning of the input as an integer
            istringstream iss{input.substr(0, position)};

            // reject the command if the multiplier cannot fit in an int
            if (!(iss >> result.multiplier)) {
                return Command{};
            }
        }
    }

    // check whether the matched command requires an argument
    if (info.needsArgument) {
        // reject the command if its required argument is missing
        if (argument.empty()) {
            return Command{};
        }

        // store the argument in the result
        result.argument = argument;
    } else if (!argument.empty()) {
        // reject the command if it has an argument when none is allowed
        return Command{};
    }

    // store the matched command type and return the completed command
    result.type = info.type;
    return result;
}
