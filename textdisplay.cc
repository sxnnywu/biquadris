export module textdisplay;

import observer;
import gameview;
import <iostream>;

// observes changes to the game and prints the current game view as text
export class TextDisplay : public Observer {
    // stores the output stream used to display the game
    std::ostream *out;

public:
    // creates the text display and uses the provided output stream
    // defaults to standard console output when no stream is specified
    explicit TextDisplay(std::ostream &out = std::cout);

    // updates the text display whenever the game view changes
    void update(const GameView &view) override;
};
