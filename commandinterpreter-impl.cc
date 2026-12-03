module commandinterpreter;

import <string>;
import <map>;
import <cctype>;
import <charconv>;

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
    using enum CommandInfo::Multiplier;

    commands["left"] = {CommandType::Left, false, Repeat};
    commands["right"] = {CommandType::Right, false, Repeat};
    commands["down"] = {CommandType::Down, false, Repeat};

    commands["clockwise"] = {CommandType::Clockwise, false, Repeat};
    commands["counterclockwise"] =
        {CommandType::Counterclockwise, false, Repeat};

    commands["drop"] = {CommandType::Drop, false, Repeat};

    commands["levelup"] = {CommandType::LevelUp, false, Repeat};
    commands["leveldown"] = {CommandType::LevelDown, false, Repeat};

    commands["norandom"] = {CommandType::NoRandom, true, Ignore};
    commands["random"] = {CommandType::Random, false, Ignore};
    commands["sequence"] = {CommandType::Sequence, true, Reject};

    commands["restart"] = {CommandType::Restart, false, Ignore};
}

Command CommandInterpreter::parse(const string &line) const {
    Command result;

    const string input = trim(line);

    size_t position = 0;

    while (position < input.length() &&
           isdigit(static_cast<unsigned char>(input[position]))) {
        ++position;
    }

    const bool hasMultiplier = position > 0;
    const string command = trim(input.substr(position));

    if (command.empty()) {
        return Command{};
    }

    size_t end = command.find_first_of(" \t");

    string word = command.substr(0, end);
    string argument;

    if (end != string::npos) {
        argument = trim(command.substr(end + 1));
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
    using enum CommandInfo::Multiplier;
    CommandInfo info{CommandType::Invalid, false, Reject};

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

    if (hasMultiplier) {
        if (info.multiplier == Reject) {
            return Command{};
        }
        if (info.multiplier == Repeat) {
            const char *digitsEnd = input.data() + position;
            const auto parsed =
                from_chars(input.data(), digitsEnd, result.multiplier);
            if (parsed.ec != errc{} || parsed.ptr != digitsEnd) {
                return Command{};
            }
        }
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
