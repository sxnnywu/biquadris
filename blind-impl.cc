module blind;

import boardview;

// mask
void Blind::mask(BoardView &view) const {

  // hide rows 3–12 and columns 3–9
  for (int row = 2; row < 12; ++row) {
    for (int col = 2; col < 9; ++col) {
      view[row][col] = '?';
    }
  }
}
