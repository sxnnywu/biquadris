module textdisplay;
import gameview;
import <iostream>;

using namespace std;

TextDisplay::TextDisplay(ostream &out) : out{&out} {}

void TextDisplay::update(const GameView &view) {
    *out << "Level: " << view.players[0].level
         << "                 Level: " << view.players[1].level << '\n';

    *out << "Score: " << view.players[0].score
         << "                 Score: " << view.players[1].score << '\n';

    *out << "-----------                 -----------\n";

    for (int row = 3; row < 18; ++row) {
        for (int col = 0; col < 11; ++col) {
            char cell = view.players[0].cells[row][col];
            *out << (cell == '\0' ? ' ' : cell);
        }

        *out << "                 ";

        for (int col = 0; col < 11; ++col) {
            char cell = view.players[1].cells[row][col];
            *out << (cell == '\0' ? ' ' : cell);
        }

        *out << '\n';
    }

    *out << "-----------                 -----------\n";

    *out << "Next:                       Next:\n";

    for (int row = 0; row < 4; ++row) {
        for (int col = 0; col < 4; ++col) {
            char cell = view.players[0].nextBlock[row][col];
            *out << (cell == '\0' ? ' ' : cell);
        }

        *out << "                         ";

        for (int col = 0; col < 4; ++col) {
            char cell = view.players[1].nextBlock[row][col];
            *out << (cell == '\0' ? ' ' : cell);
        }

        *out << '\n';
    }

    *out << "High Score: " << view.highScore << '\n';
}
