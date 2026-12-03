export module graphicsdisplay;
// graphical display for both players

import <optional>;
import <string>;
import gameview;
import observer;
import xwindow;
using namespace std;

export class GraphicsDisplay : public Observer {
  Xwindow window;
  optional<GameView> previousView;
  string inputPrompt;
  string::size_type inputCaret = string::npos;

  void drawFrame();
  void drawInputPrompt();

 public:
  GraphicsDisplay();
  void update(const GameView &v) override;
  void repaint();
  int connectionFd() const;
  optional<WindowEvent> nextEvent();
  void setInputPrompt(const string &prompt = {}, string::size_type caret = string::npos);
};
