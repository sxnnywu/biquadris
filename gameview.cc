module textdisplay;

import <iostream>;
import <string>;
import gameview;

using namespace std;

namespace {
    void printPlayer(const PlayerView &player, int number) {
        cout << "Player " << number << '\n';
        cout << "Level: " << player.level << '\n';
        cout << "Score: " << player.score << '\n';

        for (int row = 3; row < 18; ++row) {
            for (int col = 0; col < 11; ++col) {
                cout << player.cells[row][col];
            }
            cout << '\n';
        }

        cout << "-----------\n";
        cout << "Next: " << player.nextBlock << '\n';

        if (player.lost) {
            cout << "GAME OVER\n";
        }
        cout << '\n';
    }
}

void TextDisplay::update(const GameView &view) {
    cout << "\n================================\n";
    cout << "             BIQUADRIS\n";
    cout << "================================\n";

    printPlayer(view.players[0], 1);
    printPlayer(view.players[1], 2);

    cout << "High Score: " << view.highScore << '\n';
    cout << "Current Player: " << view.activePlayer + 1 << '\n';

    if (view.gameOver) {
        cout << "\nGAME OVER\n";
    }

    cout << "================================\n";
}
