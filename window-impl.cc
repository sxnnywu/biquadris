module;
#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <unistd.h>
module xwindow;
import <iostream>;
import <cstdlib>;
import <optional>;
import <string>;

using namespace std;

namespace {
optional<WindowEvent> translateKey(XKeyEvent &event, bool repeated) {
  if (event.state & (ControlMask | Mod1Mask | Mod4Mask)) {
    return nullopt;
  }

  KeySym symbol;
  char character;
  const int length = XLookupString(&event, &character, 1, &symbol, nullptr);
  WindowEvent result{WindowEventType::Key, WindowKey::Character, '\0',
                     repeated};
  switch (symbol) {
    case XK_Left:
    case XK_KP_Left:
      result.key = WindowKey::Left;
      break;
    case XK_Right:
    case XK_KP_Right:
      result.key = WindowKey::Right;
      break;
    case XK_Up:
    case XK_KP_Up:
      result.key = WindowKey::Up;
      break;
    case XK_Down:
    case XK_KP_Down:
      result.key = WindowKey::Down;
      break;
    case XK_Return:
    case XK_KP_Enter:
    case XK_ISO_Enter:
      result.key = WindowKey::Enter;
      break;
    case XK_Escape:
      result.key = WindowKey::Escape;
      break;
    case XK_BackSpace:
      result.key = WindowKey::Backspace;
      break;
    case XK_Home:
    case XK_KP_Home:
      result.key = WindowKey::Home;
      break;
    case XK_End:
    case XK_KP_End:
      result.key = WindowKey::End;
      break;
    case XK_Delete:
    case XK_KP_Delete:
      result.key = WindowKey::Delete;
      break;
    default:
      if (length != 1 || character < ' ' || character > '~') {
        return nullopt;
      }
      result.character = character;
  }
  return result;
}
}  // namespace

Xwindow::Xwindow(int width, int height) {
  d = XOpenDisplay(NULL);
  if (d == NULL) {
    cerr << "Cannot open display" << endl;
    exit(1);
  }
  s = DefaultScreen(d);
  w = XCreateSimpleWindow(d, RootWindow(d, s), 10, 10, width, height, 1,
                          BlackPixel(d, s), WhitePixel(d, s));
  XSelectInput(d, w,
               ExposureMask | KeyPressMask | KeyReleaseMask | FocusChangeMask |
                   KeymapStateMask | StructureNotifyMask);
  XStoreName(d, w, "Biquadris");
  wmProtocols = XInternAtom(d, "WM_PROTOCOLS", False);
  wmDeleteWindow = XInternAtom(d, "WM_DELETE_WINDOW", False);
  XSetWMProtocols(d, w, &wmDeleteWindow, 1);

  Bool supported = False;
  detectableRepeat =
      XkbSetDetectableAutoRepeat(d, True, &supported) && supported;
  XMapRaised(d, w);

  Pixmap pix =
      XCreatePixmap(d, w, width, height, DefaultDepth(d, DefaultScreen(d)));
  gc = XCreateGC(d, pix, 0, (XGCValues *)0);
  // design choice, free the pixmap earlier instead of keeping it
  // until program closes
  XFreePixmap(d, pix);

  XFlush(d);
  XFlush(d);

  // Set up colours.
  XColor xcolour;
  Colormap cmap;
  char color_vals[10][10] = {"white", "black",  "red",     "green",  "blue",
                             "cyan",  "yellow", "magenta", "orange", "brown"};

  cmap = DefaultColormap(d, DefaultScreen(d));
  // changed to loop through all 10 colours,
  // 7 block types, star block (brown), empty cell (white), borders/text (black)
  for (int i = 0; i < 10; ++i) {
    XParseColor(d, cmap, color_vals[i], &xcolour);
    XAllocColor(d, cmap, &xcolour);
    colours[i] = xcolour.pixel;
  }

  XSetForeground(d, gc, colours[Black]);

  // Make window non-resizeable.
  XSizeHints hints;
  hints.flags = (USPosition | PSize | PMinSize | PMaxSize);
  hints.height = hints.base_height = hints.min_height = hints.max_height =
      height;
  hints.width = hints.base_width = hints.min_width = hints.max_width = width;
  XSetNormalHints(d, w, &hints);

  XSynchronize(d, True);

  usleep(1000);
}

Xwindow::~Xwindow() {
  XFreeGC(d, gc);
  XCloseDisplay(d);
}

void Xwindow::fillRectangle(int x, int y, int width, int height, int colour) {
  if (w == None) return;
  XSetForeground(d, gc, colours[colour]);
  XFillRectangle(d, w, gc, x, y, width, height);
  XSetForeground(d, gc, colours[Black]);
}

void Xwindow::drawString(int x, int y, string msg) {
  if (w == None) return;
  XDrawString(d, w, DefaultGC(d, s), x, y, msg.c_str(), msg.length());
}

int Xwindow::connectionFd() const { return ConnectionNumber(d); }

optional<WindowEvent> Xwindow::nextEvent() {
  while (XPending(d)) {
    XEvent event;
    XNextEvent(d, &event);
    switch (event.type) {
      case Expose:
        if (event.xexpose.count == 0) {
          return WindowEvent{WindowEventType::Repaint};
        }
        break;
      case ClientMessage:
        if (event.xclient.message_type == wmProtocols &&
            event.xclient.format == 32 &&
            static_cast<Atom>(event.xclient.data.l[0]) == wmDeleteWindow) {
          return WindowEvent{WindowEventType::Close};
        }
        break;
      case DestroyNotify:
        w = None;
        return WindowEvent{WindowEventType::Close};
      case FocusOut:
        keyDown.fill(false);
        break;
      case KeymapNotify:
        // The server sends the keys already held when this window gains focus.
        for (unsigned int code = 0; code < keyDown.size(); ++code) {
          keyDown[code] =
              (event.xkeymap.key_vector[code / 8] & (1 << (code % 8))) != 0;
        }
        break;
      case KeyRelease:
        if (!detectableRepeat && XPending(d)) {
          // Servers with classic autorepeat send adjacent release/press pairs.
          XEvent next;
          XPeekEvent(d, &next);
          if (next.type == KeyPress && next.xkey.window == event.xkey.window &&
              next.xkey.keycode == event.xkey.keycode &&
              next.xkey.time == event.xkey.time) {
            break;
          }
        }
        keyDown[event.xkey.keycode] = false;
        break;
      case KeyPress: {
        const bool repeated = keyDown[event.xkey.keycode];
        keyDown[event.xkey.keycode] = true;
        if (auto key = translateKey(event.xkey, repeated)) {
          return key;
        }
        break;
      }
    }
  }
  return nullopt;
}
