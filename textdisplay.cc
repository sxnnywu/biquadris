export module textdisplay;

import observer;
import gameview;
import <iostream>;

export class TextDisplay : public Observer {
    std::ostream *out;

public:
    explicit TextDisplay(std::ostream &out = std::cout);

    void update(const GameView &view) override;
};
