
// tests the course graphics library inside our project

import <iostream>;
import <string>;
import xwindow;

using namespace std;

int main() {
  Xwindow window{400, 560};

  window.drawString(30, 30, "BIQUADRIS");
  window.drawString(30, 50, "Level: 4");
  window.drawString(30, 70, "Score: 0");

  int cellSize = 24;
  int startX = 30;
  int startY = 100;

  // draw an empty board with 18 rows and 11 columns
  for (int row = 0; row < 18; row++) {
    for (int col = 0; col < 11; col++) {
      int x = startX + col * cellSize;
      int y = startY + row * cellSize;

      // black rectangle acts as the border of the cell
      window.fillRectangle(x, y, cellSize, cellSize, Xwindow::Black);

      // smaller white rectangle leaves a visible border
      window.fillRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2,
                           Xwindow::White);
    }
  }

  // draw a cyan I block at the bottom of the board
  for (int col = 0; col < 4; col++) {
    int x = startX + col * cellSize;
    int y = startY + 17 * cellSize;

    window.fillRectangle(x + 1, y + 1, cellSize - 2, cellSize - 2,
                         Xwindow::Cyan);
  }

  // draw a brown star in the centre column
  int starX = startX + 5 * cellSize;
  int starY = startY + 17 * cellSize;

  window.fillRectangle(starX + 1, starY + 1, cellSize - 2, cellSize - 2,
                       Xwindow::Brown);

  // keep the window open until the user enters a character
  cout << "Enter any character to close the window." << endl;

  char c;
  cin >> c;

  return 0;
}
