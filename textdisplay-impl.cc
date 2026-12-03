module textdisplay;

import gameview;
import <iostream>;

using namespace std;

// connects the text display to the output stream where the game will be printed
TextDisplay::TextDisplay(ostream &out) : out{&out} {}

// prints both players' boards, next-block previews, and the current game status
void TextDisplay::update(const GameView &view) {
    // print the game title and top border
    *out << "\n================================\n";
    *out << "             BIQUADRIS\n";
    *out << "================================\n";

    // display each player's information and board
    for (int player = 0; player < 2; ++player) {
        const PlayerView &p = view.players[player];

        *out << "\nPlayer " << player + 1 << '\n';
        *out << "Level: " << p.level << '\n';
        *out << "Score: " << p.score << '\n';

        *out << "-----------\n";

        // include the reserve rows so the entire active block is visible
        for (int row = 0; row < 18; ++row) {
            for (int col = 0; col < 11; ++col) {
                char cell = p.cells[row][col];

                // display empty cells as spaces instead of null characters
                *out << (cell == '\0' ? ' ' : cell);
            }
            *out << '\n';
        }

        *out << "-----------\n";
        *out << "Next:\n";

        // print the player's next block preview
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                char cell = p.nextBlock[row][col];
                *out << (cell == '\0' ? ' ' : cell);
            }
            *out << '\n';
        }

        // indicate when this player has lost
        if (p.lost) {
            *out << "GAME OVER\n";
        }
    }

    // display information shared by both players
    *out << "\nHigh Score: " << view.highScore << '\n';
    *out << "Current Player: " << view.activePlayer + 1 << '\n';

    // display the overall game status when the game has ended
    if (view.gameOver) {
        *out << "\nGAME OVER\n";
    }

    *out << "================================\n";
}
