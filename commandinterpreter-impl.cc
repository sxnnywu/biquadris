module commandinterpreter;

import <string>;
import <map>;
import <cctype>;
import <limits>;

using namespace std;

namespace {
    string trim(const string &str) {
        size_t start = 0;
        size_t end = str.length();

        while (start < end &&
               isspace(static_cast<unsigned char>(str[start]))) {
            ++start;
        }

        while (end > start &&
               isspace(static_cast<unsigned char>(str[end - 1]))) {
            --end;
        }

        return str.substr(start, end - start);
    }

    bool validBlock(char block) {
        return block == 'I' || block == 'J' ||
               block == 'L' || block == 'O' ||
               block == 'S' || block == 'Z' ||
               block == 'T';
    }
}

CommandInterpreter::CommandInterpreter() {
    commands["left"] = {CommandType::Left, false, true};
    commands["right"] = {CommandType::Right, false, true};
    commands["down"] = {CommandType::Down, false, true};

    commands["clockwise"] = {CommandType::Clockwise, false, true};
    commands["counterclockwise"] =
        {CommandType::Counterclockwise, false, true};

    commands["drop"] = {CommandType::Drop, false, true};

    commands["levelup"] = {CommandType::LevelUp, false, true};
    commands["leveldown"] = {CommandType::LevelDown, false, true};

    commands["norandom"] = {CommandType::NoRandom, true, false};
    commands["random"] = {CommandType::Random, false, false};
    commands["sequence"] = {CommandType::Sequence, true, false};

    commands["restart"] = {CommandType::Restart, false, false};
}

Command CommandInterpreter::parse(const string &line) const {
    Command result;

    string input = trim(line);

    if (input.empty()) {
        return result;
    }

    size_t position = 0;

    while (position < input.length() &&
           isdigit(static_cast<unsigned char>(input[position]))) {
        ++position;
    }

    bool hasMultiplier = position > 0;

    if (hasMultiplier) {
        try {
            size_t used = 0;
            result.multiplier = stoi(input.substr(0, position), &used);

            if (used != position || result.multiplier <= 0) {
                return Command{};
            }
        } catch (...) {
            return Command{};
        }

        input = trim(input.substr(position));
    }

    if (input.empty()) {
        return Command{};
    }

    size_t end = input.find_first_of(" \t");

    string word = input.substr(0, end);
    string argument;

    if (end != string::npos) {
        argument = trim(input.substr(end + 1));
    }

    if (word.length() == 1 && validBlock(word[0])) {
        if (!argument.empty() || hasMultiplier) {
            return Command{};
        }

        result.type = CommandType::ReplaceBlock;
        result.blockType = word[0];
        return result;
    }

    for (char &ch : word) {
        ch = static_cast<char>(
            tolower(static_cast<unsigned char>(ch))
        );
    }

    auto found = commands.find(word);
    CommandInfo info{CommandType::Invalid, false, false};

    if (found != commands.end()) {
        info = found->second;
    } else {
        int matches = 0;

        for (const auto &entry : commands) {
            if (word.length() <= entry.first.length() &&
                entry.first.substr(0, word.length()) == word) {
                info = entry.second;
                ++matches;
            }
        }

        if (matches != 1) {
            return Command{};
        }
    }

    if (hasMultiplier && !info.allowsMultiplier) {
        return Command{};
    }

    if (info.needsArgument) {
        if (argument.empty()) {
            return Command{};
        }

        result.argument = argument;
    } else if (!argument.empty()) {
        return Command{};
    }

    result.type = info.type;
    return result;
}
