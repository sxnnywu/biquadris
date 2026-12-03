module;
#include <X11/Xlib.h>
export module xwindow;
import <array>;
import <optional>;
import <string>;

export enum class WindowKey {
  Character,
  Left,
  Right,
  Up,
  Down,
  Enter,
  Escape,
  Backspace,
  Home,
  End,
  Delete
};

export enum class WindowEventType { Key, Repaint, Close };

export struct WindowEvent {
  WindowEventType type;
  WindowKey key = WindowKey::Character;
  char character = '\0';
  bool repeated = false;
};

export class Xwindow {
  Display *d;
  Window w;
  int s;
  GC gc;
  unsigned long colours[10];
  Atom wmProtocols;
  Atom wmDeleteWindow;
  bool detectableRepeat;
  std::array<bool, 256> keyDown{};

 public:
  Xwindow(int width = 500,
          int height = 500);  // Constructor; displays the window.
  ~Xwindow();                 // Destructor; destroys the window.
  Xwindow(const Xwindow &) = delete;
  Xwindow &operator=(const Xwindow &) = delete;

  // Available colours.
  enum {
    White = 0,
    Black,
    Red,
    Green,
    Blue,
    Cyan,
    Yellow,
    Magenta,
    Orange,
    Brown
  };

  // Draws a rectangle
  void fillRectangle(int x, int y, int width, int height, int colour = Black);

  // Draws a string
  void drawString(int x, int y, std::string msg);

  // Drain pending window events before waiting on the connection descriptor.
  int connectionFd() const;
  std::optional<WindowEvent> nextEvent();
};
