module commandinterpreter;

import <string>;
import <map>;
import <cctype>;
import <stdexcept>;

using namespace std;

// removes spaces from the beginning and end of a string
string trim(const string &str) {
    size_t start = 0;

    while (start < str.length() &&
           isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }

    size_t end = str.length();

    while (end > start &&
           isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }

    return str.substr(start, end - start);
}

// creates the command registry
CommandInterpreter::CommandInterpreter() {
    commands["left"] = {CommandType::Left, false, true};
    commands["right"] = {CommandType::Right, false, true};
    commands["down"] = {CommandType::Down, false, true};
    commands["clockwise"] = {CommandType::Clockwise, false, true};
    commands["counterclockwise"] = {CommandType::Counterclockwise, false, true};
    commands["drop"] = {CommandType::Drop, false, true};

    commands["levelup"] = {CommandType::LevelUp, false, true};
    commands["leveldown"] = {CommandType::LevelDown, false, true};

    commands["norandom"] = {CommandType::NoRandom, true, false};
    commands["random"] = {CommandType::Random, false, false};
    commands["sequence"] = {CommandType::Sequence, true, true};

    commands["restart"] = {CommandType::Restart, false, false};
}

// reads one line and converts it into a command
Command CommandInterpreter::parse(const string &line) const {
    Command result;

    string input = trim(line);

    if (input.empty()) {
        return result;
    }

    // reads an optional multiplier
    size_t position = 0;

    while (position < input.length() &&
           isdigit(static_cast<unsigned char>(input[position]))) {
        ++position;
    }

    bool hasMultiplier = position > 0;

    if (hasMultiplier) {
        try {
            result.multiplier = stoi(input.substr(0, position));
        } catch (const out_of_range &) {
            return result;
        }

        input = trim(input.substr(position));
    }

    if (input.empty()) {
        return Command{};
    }

    // separates the command name from its argument
    size_t end = input.find_first_of(" \t");

    string word = input.substr(0, end);
    string argument;

    if (end != string::npos) {
        argument = trim(input.substr(end + 1));
    }

    // checks for block replacement commands
    if (word.length() == 1 &&
        word[0] >= 'A' && word[0] <= 'Z') {
        char block = word[0];

        if (block == 'I' || block == 'J' || block == 'L' ||
            block == 'O' || block == 'S' || block == 'T' ||
            block == 'Z') {

            if (!argument.empty()) {
                return Command{};
            }

            result.type = CommandType::ReplaceBlock;
            result.blockType = block;
            return result;
        }
    }

    // converts the command name to lowercase
    for (char &ch : word) {
        ch = static_cast<char>(
            tolower(static_cast<unsigned char>(ch))
        );
    }

    // looks for an exact command name first
    auto found = commands.find(word);

    if (found != commands.end()) {
        result.type = found->second.type;

        if (hasMultiplier && !found->second.allowsMultiplier) {
            return Command{};
        }

        if (found->second.needsArgument) {
            if (argument.empty()) {
                return Command{};
            }

            result.argument = argument;
        } else if (!argument.empty()) {
            return Command{};
        }

        return result;
    }

    // checks whether the command is a unique prefix
    int matches = 0;
    CommandInfo matchedInfo{CommandType::Invalid, false, false};

    for (const auto &entry : commands) {
        if (entry.first.length() >= word.length() &&
            entry.first.substr(0, word.length()) == word) {
            ++matches;
            matchedInfo = entry.second;
        }
    }

    if (matches != 1) {
        return Command{};
    }

    result.type = matchedInfo.type;

    if (hasMultiplier && !matchedInfo.allowsMultiplier) {
        return Command{};
    }

    if (matchedInfo.needsArgument) {
        if (argument.empty()) {
            return Command{};
        }

        result.argument = argument;
    } else if (!argument.empty()) {
        return Command{};
    }

    return result;
}

