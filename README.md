# Biquadris

## Controls

From the repository directory, run `./biquadris` to see both displays and enter
commands in the terminal. Run `./biquadris -text` for terminal-only play.

Level 0 reads pieces from `sequence1.txt` for Player 1 and `sequence2.txt` for
Player 2. Use `-scriptfile1 <file>` or `-scriptfile2 <file>` to choose a different
file for either player.

### Optional window controls

Run `./biquadris -keyboard` and focus the game window to use these controls.
Both players share them. You can still type commands in the terminal.
`-keyboard` requires the graphics window and is incompatible with `-text`.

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
