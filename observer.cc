export module observer;
// base class for both displays

import gameview;

export class Observer {
 public:
  virtual void update(const GameView &v) = 0;
  virtual ~Observer() = default;
};
