// defines the observer interface used by game displays
export module observer;

import gameview;

// observers receive updates when the game view changes
export class Observer {
public:
    virtual void update(const GameView &view) = 0;
    virtual ~Observer();
};
