# Biquadris

## Setup

- To connect from Mac: open XQuartz, then run:

  ```
  ssh -Y YOUR_WATIAM@linux.student.cs.uwaterloo.ca
  ```
To compile outside the Waterloo environment (requires a compatible GCC compiler with C++20 module support, GNU Make and X11 libraries):

  make CXX=g++

To specify a particular compiler version (for example, GCC 14):

  make CXX=g++-14

- To open the project:

  ```
  cd ~/cs246/biquadris
  ```

- To compile:

  ```
  make
  ```

- To recompile from scratch:

  ```
  make clean && make
  ```

- If graphics do not open:

  ```
  echo $DISPLAY
  ```

  The display should not be empty.


## Start the game

- Start normally (graphics and text):

  ```
  ./biquadris
  ```

- Start with keyboard enhancement:

  ```
  ./biquadris -keyboard
  ```

- Start in text-only mode:

  ```
  ./biquadris -text
  ```

- Start at a specific level (0–4):

  ```
  ./biquadris -startlevel 2
  ```

- Start with a specific random seed:

  ```
  ./biquadris -seed 123
  ```

- Start with a custom Player 1 sequence:

  ```
  ./biquadris -scriptfile1 sequence2.txt
  ```

- Start with a custom Player 2 sequence:

  ```
  ./biquadris -scriptfile2 sequence1.txt
  ```

- Combine options:

  ```
  ./biquadris -keyboard -startlevel 3 -seed 123
  ```

Default starting level: 0. Default seed: 1. Default sequences: `sequence1.txt` for Player 1 and `sequence2.txt` for Player 2. Keyboard mode cannot be combined with text-only mode.

## Terminal controls

- `left` / `right` / `down`: move the current block
- `clockwise` / `counterclockwise`: rotate 90 degrees
- `drop`: drop the block and end the turn after any special action
- `levelup` / `leveldown`: change the active player's level
- `restart`: restart the game (high score is preserved)
- `I` / `J` / `L` / `O` / `S` / `Z` / `T`: replace the current block
- `norandom filename`: use a fixed block sequence at levels 3–4
- `random`: restore random generation at levels 3–4
- `sequence filename`: run commands from a file

## Shortcuts and multipliers

- `lef` / `ri` / `cl`: abbreviations for left / right / clockwise (prefix must be unambiguous)
- `3right`: attempt three right moves
- `2clockwise`: attempt two clockwise rotations
- `2drop`: perform up to two drops across successive turns
- `0left`: no movement

Movement, rotation, drop and level changes accept multipliers. `restart`, `random` and `norandom` ignore multipliers. `sequence` and single-letter block replacement commands do not accept multipliers.

## Enhancement controls

Start with `./biquadris -keyboard` and click the game window.

- Left / Right / Down arrows: move (hold to repeat during the current turn)
- Up arrow or X: rotate clockwise
- Z: rotate counterclockwise
- Space: drop
- + / -: level up / down
- /: open the graphical command prompt
- Enter: execute the typed command
- Esc: cancel the prompt
- Left / Right: move the cursor while typing
- Home / End: jump to the beginning / end of the command
- Backspace / Delete: edit the command

Terminal commands remain available with the keyboard enhancement enabled.

## Special actions

Triggered when a player clears two or more rows in one drop.

- `blind`: hide part of the opponent's board until their next drop
- `heavy`: opponent's block falls two extra rows after horizontal moves; if it cannot fall both rows, it drops and the turn ends
- `force Z`: replace the opponent's current block (any valid block letter); opponent loses if it cannot spawn
- `none`: skip the special action

Terminal: type the action name. For Force, type `force Z` or type `force` and then the block letter separately.

Keyboard special-action menu:

- 1 / 2 / 3: select Blind / Heavy / Force
- Left / Right + Enter: highlight and select an action
- I / J / L / O / S / Z / T: select a block for Force
- /: enter a typed special action
- Esc: skip the menu or Force selection (returns to the menu when editing a special-action command)

## Difficulty levels

- Level 0: repeat blocks from the player's sequence file
- Level 1: S/Z each 1/12; other blocks each 1/6
- Level 2: all blocks equally likely (1/7 each)
- Level 3: S/Z each 2/9; other blocks each 1/9; generated blocks fall one extra row after movement or rotation
- Level 4: same as Level 3, plus a centre-column star block every five consecutive placements without clearing a row

Each player has an independent level. Heavy blocks retain their inherent heaviness after a level change.

## Exit

- Ctrl+D: exit through the terminal
- Close the graphical window: exit the game
