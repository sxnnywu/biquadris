# Biquadris

## Controls

Launch the game with a block sequence file for each player, then focus the game
window. Both players share these controls.

```sh
./biquadris -scriptfile1 player1.txt -scriptfile2 player2.txt
```

| Key | Action |
| --- | --- |
| Left, Right, Down | Move the current piece. Hold to repeat. |
| Up or X | Rotate clockwise. |
| Z | Rotate counterclockwise. |
| Space | Drop one piece per press. |
| + or - | Raise or lower the current player's level. |
| / | Open the command prompt. Enter runs the command and Esc cancels. |

Clearing two or more rows in one drop opens the special action menu.
Press **1** for Blind, **2** for Heavy, or **3** for Force. You can also select
with Left and Right, then press Enter. For Force, press a piece letter
(**I**, **J**, **L**, **O**, **S**, **Z**, or **T**). You can also press **/** at
the special action menu and enter a command such as `force Z`. Esc skips the
action or takes you back to the menu when the prompt is open.

You can also enter text commands in the terminal that launched the game.
Use `-text` to play entirely through that terminal.
