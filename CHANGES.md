# What changed in DX

## 0.1

2026-11-28. The first version, with one round of fixes after review.

- The bytes view: rows of 16 bytes (8 beside the fields panel), a
  cursor, and a status row with the byte and the 16-bit and 32-bit
  numbers at the cursor. Safe up to the largest file a `long` holds.
- The text view (F4). A line ends at a line feed; where 4096 bytes go by
  with none, a line breaks at the next multiple of 4096, so the view is
  as quick on a file with no line feeds as on text.
- Go to (F5): hex, # and decimal, +N and -N, with spaces allowed after
  the sign. Find and Find again (F7, Shift+F7): a wrong or empty entry
  leaves the last pattern for Find again. View > 50 lines.
- The fields panel (F2) and About the file, for ten kinds of file: DOS
  programs (and DJGPP's COFF header), BMP, PCX, GIF, PNG, WAV, ZIP,
  gzip, tar and text. No two fields lie over each other, and no value is
  empty. While the panel has the keys, the status row shows the lit
  field's whole value.
- The manual (F1, `DX.TXT`), the course (`TOUR.md`), the package
  (`dx-0.1.ddev`, with DX.EXE stripped).
- Built on TK, the DOSDev Toolkit, at commit 7ff40a9 (`SHARED.md`).
