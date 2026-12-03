export module commandinterpreter;

import <string>;
import <map>;

// represents all commands that the player can enter during the game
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

// stores the rules and information associated with each registered command
export struct CommandInfo {
    // determines how a command handles an optional multiplier
    enum class Multiplier {
        Repeat,  
        Ignore,  
        Reject   
    };

    CommandType type;          
    bool needsArgument;       
    Multiplier multiplier;     

// stores the result of parsing a line of user input
export struct Command {
    CommandType type = CommandType::Invalid; 
    int multiplier = 1;                      
    char blockType = '\0';                   
    std::string argument;                    
};

// reads user input and converts it into a structured command
export class CommandInterpreter {
    // stores each supported command and its associated parsing rules
    std::map<std::string, CommandInfo> commands;

public:
    // creates the interpreter and registers all supported commands
    CommandInterpreter();

    // parses an input line and returns the corresponding command information
    // returns an invalid command when the input does not follow the required rules
    Command parse(const std::string &line) const;
};
