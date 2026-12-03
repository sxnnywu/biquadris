module textdisplay;

import gameview;
import <iostream>;

using namespace std;

TextDisplay::TextDisplay(ostream &out) : out{&out} {}

void TextDisplay::update(const GameView &view) {
    *out << "\n================================\n";
    *out << "             BIQUADRIS\n";
    *out << "================================\n";

    for (int player = 0; player < 2; player++) {
        const PlayerView &p = view.players[player];

        *out << "\nPlayer " << player + 1 << '\n';
        *out << "Level: " << p.level << '\n';
        *out << "Score: " << p.score << '\n';

        *out << "-----------\n";

        for (int row = 0; row < 18; row++) {
            for (int col = 0; col < 11; ++col) {
                char cell = p.cells[row][col];
                *out << (cell == '\0' ? ' ' : cell);
            }
            *out << '\n';
        }

        *out << "-----------\n";
        *out << "Next:\n";

        for (int row = 0; row < 4; row++) {
            for (int col = 0; col < 4; ++col) {
                char cell = p.nextBlock[row][col];
                *out << (cell == '\0' ? ' ' : cell);
            }
            *out << '\n';
        }

        if (p.lost) {
            *out << "GAME OVER\n";
        }
    }

    *out << "\nHigh Score: " << view.highScore << '\n';
    *out << "Current Player: " << view.activePlayer + 1 << '\n';

    if (view.gameOver) {
        *out << "\nGAME OVER\n";
    }

    *out << "================================\n";
}
