# DX 0.2: design and plan

Written 2026-11-29. DX 0.1 is released (on main, tagged). 0.2 moves DX
onto TK 0.2, lets it use the whole of any text screen TK can set, and
shows BMP and PCX pictures.

## What, and why

1. **TK 0.2.** `tk_status_parts` in place of DX's own `add_part`,
   `tk_window_foot` in place of writing over the frame, `tk_peek` so a
   search takes only Esc and leaves other keys waiting, `TK_A_MARK1` and
   `TK_A_MARK2` for the fields' colours. TK's new key order (F keys and
   Ctrl and Alt items before the program) is checked for every key in
   every state of DX.
2. **Screen sizes.** View > Screen size (`tk_pick_size`) replaces View >
   50 lines. The size is saved in `DX.CFG` beside `DX.EXE`, as `size =
   132x43`, and set again at the start. Saving is best effort: a place
   DX can't write to is no error.
3. **Bytes a row from the width.** As many bytes a row as fit, in
   multiples of 8, grouped in 8s: 16 at 80 columns, 32 at 132 columns,
   8 at 80 columns beside the fields panel, 24 at 132 columns beside it.
   The text view uses the whole width.
4. **The picture view (F9).** For BMP and PCX: TK's screen is left, a
   256-colour mode is set, the picture is drawn, a key is waited for, and
   the text screen comes back as it was. The parts:
   - `PICTURE.H`, `PICBMP.C`, `PICPCX.C`: plain C. `dx_pic_info` reads
     the header and says whether the picture can be shown, or why not;
     `dx_pic_decode` fills the caller's buffer of colour numbers, one
     byte a pixel, top row first, and a palette of 256 colours. Through
     `dx_byte` only, never outside the file or the buffer.
   - `PICVIEW.C`: plain C. Which mode (the smallest that holds the
     picture, else the largest and a whole-number step down), the view's
     keys (arrows scroll, + and - zoom, Esc or Enter return), and
     drawing a frame from the picture by nearest pixel.
   - `PICDOS.C`: the only new file that knows DOS: VGA mode 13h, VESA
     modes 101h (640 x 480) and 103h (800 x 600) through the 64 KB window
     at A000h (banked; no linear frame buffer in 0.2), the palette, and
     the way back. On Linux, `tests/PICHOST.C` stands in for it.
   - BMP: 1, 4 and 8 bits with a palette, 24 and 32 bits through a fixed
     palette (a 6 x 6 x 6 colour cube and 40 greys, no dithering), RLE8,
     bottom-up and top-down. PCX: 8 bits with the palette at the end, 24
     bits in 3 planes through the same palette, 16 colours in 4 planes,
     and 2 colours. GIF is left out: its LZW decoder is more than 0.2
     needs to teach.
   - Pictures of up to 4096 pixels a side and 4,194,304 pixels are
     shown; bigger ones get a message, not a mode change.
   - The fields panel and About the file say whether the picture can be
     shown, and why not.
5. **Leaving the text screen.** TK 0.2 has no public call to give the
   screen back without running a program. DX does it in one small pair
   of functions in `PICDOS.C` (set the text mode it found again, then
   `tk_set_size` to let TK take its screen again), and asks TK for a
   pair of calls to put in their place.
6. **Documents.** The manual, README, CHANGES (0.2), TESTING, and three
   new lessons in TOUR.md: pixels from a file; PCX's run lengths; from
   text mode to graphics and back.

## Plan

1. `make tk-refresh` to TK 0.2, and the four calls above; the key order.
2. Screen sizes, `DX.CFG`, bytes a row from the width; tests at 80 x 25,
   80 x 60, 132 x 43 and 132 x 60, with the panel and without.
3. The picture decoders, test first, with a fuzz loop; the view's logic;
   `PICDOS.C`; F9.
4. Documents, the package `dx-0.2.ddev`, `dist/`.
5. A run in DOSBox-X, with screenshots, and the report.
