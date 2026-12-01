# Testing DX 0.3.3 by hand

These are the checks to do in DOS, in DOSDev, with a real screen and a
mouse. The automatic tests (`make test`) run DX on Linux with a stand-in
screen; they can't judge how DX looks, how the mouse feels, or how a
real BIOS and VGA behave. These steps ask you to.

Each step says what to do, then what you should see. When what you see
is different, write down the step's number and what happened, and go
on.

How keys are written here: **Alt+X** means hold down Alt, press X, let
go of both; **Ctrl+End** and **Shift+F7** are the same with Ctrl and
Shift. **Enter**, **Esc**, **Tab**, **F1** to **F10**, **PgUp**,
**PgDn**, **Home**, **End** and the arrows are the keys with those
names. "Type 1A0" means type those letters, then press Enter.

You need the file `dx-0.3.3.ddev` (in `dist/` of this repository).

## What is new in 0.3.2

1. Start DS, select a `.BMP` and press **Enter**.
   You should see the picture, with "Esc Back    Tab The bytes" on its
   last line. Press **Esc**: you are back in DS. Do it again and press
   **Tab**: the file's bytes in DX. Leave DX (Alt+X).
2. In DS, select a `.C` or `.TXT` file and press **F3**.
   You should see its text in DX (the key row says "F4 Bytes").

## What was new in 0.3.1

1. Start DS, select a `.BMP` and press **Enter**.
   You should see the picture at once. **Esc** shows its bytes.
2. In the Workbench, type `DX` and a `.BMP`'s name.
   You should see its bytes, as before; **F9** shows the picture.
3. Start DS from DOSDev's menu, then DX from DS, and open DX's File
   menu: the one Exit. Leave DX and DS by Exit to DOS.
   You should see "This is a DOS prompt: type EXIT to go back to
   DOSDev." above the prompt.

## What was new in 0.3

Do part A first; call these "0.3 step 1" and so on.

1. In the Workbench, type `DX E:\BIN\DX.EXE`, then press **F3**.
   You should see the picker in that file's folder, E:\BIN, not the
   list of drives.
2. Start DS, select a `.BMP` and press **Enter**: DX shows it. Press
   **F3**.
   You should see the picker in the folder DS showed. Open the File
   menu: you should see the one Exit (Alt+X), which goes back to DS.
3. In the Workbench, `CD E:\BIN`, then type `DX ..\BIN\DX.EXE`, and
   then `DX E:DX.EXE`.
   You should see the title "E:\BIN\DX.EXE" both times, with no `..`.
4. If DOSDev's menu can start DX directly (a project's Inspect), open
   the File menu there: you should see Exit to DOSDev and Exit to DOS.
   Alt+X closes the DOS session and DOSDev's menu is back.

## A. Adding DX

1. In DOSDev, choose Modules > Add a package, and pick `dx-0.3.3.ddev`.
   You should see DX listed as added.
2. Open the Workbench and type `DX`.
   You should see a menu bar (File, View, Search, Help), a window, and
   the file picker over it, titled "Open a file".
3. Press **Esc**.
   The picker closes. The status row says "No file is open. F3 opens
   one." The last row lists F1 Help, F2 Fields, F3 Open, F4 Text, F5 Go
   to, F7 Find, F10 Menu and Alt+X Exit.
4. Press **Alt+X**.
   You are back at the DOS prompt, with the screen as it was.

## B. The bytes view

5. Type `DX E:\BIN\DX.EXE`.
   The window's title is "E:\BIN\DX.EXE, " and its size in bytes. The
   first row starts `00000000  4D 5A`, and its characters start `MZ`.
   The cursor, on the first byte, is lit in the hex and among the
   characters.
6. Look at the status row.
   It starts "Offset 0 (0)  Byte 4D (77) 'M'  16-bit 23117".
7. Press **Right**, **Down**, **End**, **Home**, **PgDn**, **PgUp**.
   The cursor moves a byte, a row, to the row's last byte, to its first,
   then a window on and back. The status row follows each move.
8. Press **Ctrl+End**, then **Ctrl+Home**.
   The cursor goes to the file's last byte, on the window's last row,
   then back to byte 0.
9. Turn the mouse wheel down and up, then press the mouse on a byte, and
   then on a character.
   The rows move 3 at a time. Each press puts the cursor on that byte.
10. Press **F5** and type `800`.
    The cursor goes to offset 800 (2048). The bytes there start
    `4C 01`: the COFF header of a DJGPP program.
11. Press **F5** and type `zz`.
    A message says "'z' is not a hex digit." Enter closes it, and the
    cursor stays.

## C. The fields panel

12. Press **Ctrl+Home**, then **F2**.
    A window called "Fields" opens at the right, 34 columns wide. The
    bytes window beside it shows 8 bytes a row. Every row of both fits
    inside its frame.
13. Look at the bytes and the panel.
    The header's bytes are in two colours, by turns. The panel's first
    row, "Signature MZ", is lit, and the bytes window's bottom edge says
    "Signature: MZ".
14. Press **Right** four times.
    The bottom edge says "Pages: ..." and the panel lights that row.
15. Press **Tab**.
    The panel's frame turns to double lines, and the status row names
    the lit field with its whole value, such as "Signature: MZ  (at 0, 2
    bytes)". Press **Down** until "COFF magic" is lit, then **Enter**.
    The cursor goes to offset 800 (2048).
16. Press **Esc**, then **Right**.
    The keys are back with the bytes: the cursor moves.
17. Choose File > About the file.
    It says "Kind: DOS program (MZ).", why, "A DJGPP program: a COFF
    header follows the DOS part, at 2048.", and how many fields there
    are. Press **Enter**.
18. Press **F2**.
    The panel closes, and the rows have 16 bytes again.

## D. The text view and Find

19. Press **F3**, and open a text file of a few screens: a `.TXT` file,
    or the biggest `.C` file of one of your projects on `D:`.
    The title says its name and size.
20. Press **F4**.
    The file shows as lines of text, with no dots at the line ends. The
    last row says F4 Bytes. The status row says "Top line at offset 0
    (0)".
21. Press **Down**, **PgDn**, **Right** three times, **Home**,
    **Ctrl+End**.
    The lines move as the keys say. At Ctrl+End, the last line is on
    the window's last row.
22. Press **F7** and type `the`.
    The line that holds the next "the" (or "The") is in sight, its first
    letter lit. Press **Shift+F7** a few times: each finds the next.
23. Press **F4**.
    The bytes view shows the place you were at; the status row's byte
    is the letter found.
24. Press **F7** and type `$0D 0A`.
    The cursor goes to the next CR LF.
25. Choose File > About the file.
    It says "Kind: Text.", the number of lines, the longest line, and
    "Line ends: CR LF." Press **Enter**.

## E. Screen sizes, and a large file

26. Choose View > Screen size.
    A list of the sizes the display has: 80 x 25, 43 and 50, and the
    VESA ones up to 132 x 60, the one in use marked. Pick 132 x 43 and
    press **Enter**.
    The screen has 132 columns and 43 rows. The bytes view has 24 bytes
    a row. Press **F2**: the panel at the right, and 16 bytes a row
    beside it, every row inside its frame. Press **F2** again.
27. Press **Alt+X**, then type `DX E:\BIN\DX.EXE` again.
    DX starts at 132 x 43: it kept the size in `DX.CFG` beside `DX.EXE`.
    Choose View > Screen size, pick 80 x 25.
28. Open the largest file you have (a big `.EXE`, or a file over 1 MB).
    Press **F7**, type something that is not in it, such as `qqqqzzzz`,
    and press **Esc** while "Searching. Esc stops it." shows.
    A message says the search was stopped. Press **F7** again, type
    `qqqqzzzz`, and while it searches press **Right** three times (not
    Esc). When the search ends, the cursor moves three bytes: the keys
    waited.

## F. Pictures

You need a few pictures: a BMP of 256 colours, a BMP of millions of
colours (24 bits), a PCX, and one larger than 800 x 600. Paint programs
save them; DOSDev's graphics projects may have some.

29. Open the 256-colour BMP, and press **F2**.
    The panel's bottom edge says "F9 shows the picture". The last row
    shows "F9 Show".
30. Press **F9**.
    The screen goes to a graphics mode, and shows the picture, in the
    middle if it is smaller than the screen, on its darkest colour (black
    for most pictures). Check the colours.
31. Press **Esc**.
    DX's text screen comes back as it was: the panel, the colours, the
    mouse pointer.
32. Do the same with the 24-bit BMP and the PCX.
    The 24-bit picture's colours are close, with bands where it shades
    smoothly (DX has 256 colours for it).
33. Open the large picture, and press **F9**.
    It shows whole, made smaller by a whole number. Press **+**, then
    the arrows, **PgDn**, **Home** and **End**: the picture at its full
    size, moving. **-** goes back. **Esc**.
34. Make a cut-short picture: at the DOS prompt, copy the first part of
    a BMP, for example in DE, or ask for one. Open it, press **F9**.
    The part that is there shows; the rest is the picture's darkest
    colour.
35. Open a text file, and press **F9**.
    A message says DX shows BMP and PCX pictures. Open a GIF if you have
    one: About the file says GIF pictures are not shown in DX 0.2.
36. At 132 x 50 (View > Screen size), show a picture and come back.
    The text screen is 132 x 50 again, as it was.
37. Press **Alt+X**, then type `DIR`.
    DOS's own screen and text, as they were before DX.

## G. What to write down

- Anything that drew outside a frame, or over another window.
- Colours that are hard to read, at every size.
- Keys that did not do what the key row or the manual says.
- How long Find, Ctrl+End and F4 took on the largest file, and how
  long F9 took to show the largest picture.
- A picture that looked wrong: which file, and what you saw.
