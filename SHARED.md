# What DX shares with TK and DL

DX is built on TK, the DOSDev Toolkit. TK's files are copied into `tk/`
unchanged, from one commit of TK's repository (DOSDev-Toolkit):

Commit: `bf2436f818d333dfd3b362213b65603e977cd8f3`

| File in DX | TK's file | Changed? |
| --- | --- | --- |
| `tk/TK.H` | `TK.H` | No. Byte for byte the same. |
| `tk/TKSCREEN.C`, `tk/TKMAIN.C`, `tk/TKMENU.C`, `tk/TKDIALOG.C`, `tk/TKFILES.C`, `tk/TKINI.C`, `tk/TKDOS.C` | the same names | No. Byte for byte the same. |
| `tk/host/TKHOST.C`, `tk/host/TKTEST.H` | `host/TKHOST.C`, `host/TKTEST.H` | No. Byte for byte the same. |

`tk/TK.SHA` holds the SHA-256 of each of these files. `make test` checks
them (`tests/files.sh`), and checks that `tk/TK.SHA` lists every file in
`tk/`. That finds a file changed by mistake, not one changed together
with its line in `TK.SHA`. With TK's folder given, it also checks that
each file is TK's at the commit above, and fails if that commit is not
there; this is what proves `tk/` is TK's:

```
make test TK=/path/to/dosdev-toolkit
```

A fix to TK belongs in TK's repository, never in `tk/`. When TK has
changed, one command copies its files in again, writes new checksums and
puts TK's commit on the line above:

```
make tk-refresh TK=/path/to/dosdev-toolkit
```

It copies the files as they are in that folder. If the folder has changes
that are not committed, the line above says so.

Where TK lacked something DX needed, DX works around it in its own files;
`docs/REPORT-0.1.md` lists those places.

## DL

DL, the DOSDev Learner (Alt+L), is copied into `dl/` unchanged, from
one commit of its repository (DOSDev-Learner):

DL's commit: `626ef1312080976ee2d7089fd256cbbe59f44e92`

| File in DX | DL's file | Changed? |
| --- | --- | --- |
| `dl/DL.H`, `dl/DL.C` | `DL.H`, `DL.C` | No. Byte for byte the same. |
| `dl/DLTK.H`, `dl/DLTK.C` | `tk/DLTK.H`, `tk/DLTK.C` | No. Byte for byte the same. |
| `dl/DLLICENS.TXT` | `LICENSE` | The same words, under a name DOS can hold. |

`DL.C` reads documents and holds the Learner's behaviour; `DLTK.C`
draws it as a window with TK's calls. A fix to DL belongs in DL's
repository, never in `dl/`: copy the four files in again afterwards and
put the new commit on the line above.
