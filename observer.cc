export module observer;

import gameview;

export class Observer {
public:
    virtual void update(const GameView &view) = 0;
    virtual ~Observer();
};
