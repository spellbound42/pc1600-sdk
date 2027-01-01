# Game controls: which key and button does what

[`input.md`](input.md) describes the functions for keys and gamepad. This document is about the layout: which key and
which button does what in a game.

These constraints and rules were tried on the device in several games. For your own game they are a recommendation, the
SDK does not depend on them. The sample games follow them, so whoever knows one can play the others.

The buttons are named as in `input.md`: South, East, TL, TR and START, which is Options on a DS4 and Menu on an Xbox
controller.

## 1. Terms

- **D1. In the game:** the player controls what happens, also while the game waits for the next move. Scenes that ask for
  nothing belong to the game.
- **D2. Menu:** every screen outside the game that waits for an input, also the one at the end of a game.
- **D3. Overlaid menu:** a menu opened from the game while the game is kept. Back closes it and returns to the game. The
  pause is an exception (R10).
- **D4. Go on, back:** go on follows the normal course, back leads one level up.
- **D5. Top level:** the screen with no other one above it. Back ends the program there.
- **D6. Primary, secondary action:** the most important and the second most important action in the game, besides the
  directions.
- **D7. Normal course of the game:** all that is needed to play a game to its end. Giving up, pause and sound are not part
  of it.
- **D8. Untouched game:** the player has done nothing yet that changes the state of the game.
- **D9. (TR/South), (TL/East):** both buttons of a pair have the same role.
- **D10. Danger of skipping:** the player may still repeat an action of the game quickly while a menu appears where its
  input has a role. The menu could be gone before it was seen.

## 2. Constraints

### General

- **C1.** Each button and each key has exactly one role per context.
- **C2.** The manual has one table for the keys and one for the gamepad, with a column for each context. Each key and each
  button is in one row at most.
- **C3.** All games follow the same conventions.
- **C4.** No action skips a screen unnoticed, not even by quick tapping.
- **C5.** Keys and buttons have their usual meaning where possible.

### Joystick with one button

- **C6.** In the game it is enough for the normal course.
- **C7.** It is also enough to go on through the menus.
- **C8.** In realtime games all actions of the normal course are on the controls that `sdkPollControls` reads.

### Gamepad

- **C9.** A full gamepad does everything except pause and sound. Where speed is critical, C8 comes first.

## 3. Rules

### General

- **R1.** In games with a primary and a secondary action, (TR/South) and (TL/East) are pairs.
- **R2.** The directions of the gamepad are 4, 6 and 8, 2 on the keyboard.
- **R3.** START means the same as BREAK everywhere: give up in the game (R5), back in menus (R8). The usual "press START"
  is left out on purpose: a button that starts here and gives up there is confusing. Manuals call it the Options button
  for that reason.

### In the game

- **R4.** The primary action is on SPACE.
- **R5.** BREAK ends the current game. A menu or a new game follows. If the game is still untouched, BREAK leads one level
  up: to the menu or, if there is none, to the end of the program.

### In menus

- **R6.** ENTER goes on.
- **R7.** (TR/South) go on, as ENTER.
- **R8.** BREAK leads one level back, on the top level it ends the program.
- **R9.** (TL/East) lead back, as BREAK.
- **R10.** The pause is a menu. Go on continues the game, back ends it as BREAK does in the game.
- **R11.** In the title picture and in the pause every other key and button goes on as well, except the directions of the
  gamepad.

### Between game and menu

- **R12.** After a change between game and menu, a key or button has an effect only when it is pressed anew.
- **R13.** If a menu is in danger of being skipped (D10), the game ignores every input there for 1 s. `input.md` shows how,
  see "A page that must not be skipped by accident".
