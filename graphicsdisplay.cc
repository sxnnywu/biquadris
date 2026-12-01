export module graphicsdisplay;
// graphical display for both players

import <optional>;
import gameview;
import observer;
import xwindow;
using namespace std;

export class GraphicsDisplay : public Observer {
  Xwindow window;
  optional<GameView> previousView;

 public:
  GraphicsDisplay();
  void update(const GameView &v) override;
};
