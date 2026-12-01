export module textdisplay;

import observer;
import gameview;

export class TextDisplay : public Observer {
public:
    void update(const GameView &view) override;
};
