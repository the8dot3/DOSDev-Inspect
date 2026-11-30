# What DX shares with TK

DX is built on TK, the DOSDev Toolkit. TK's files are copied into `tk/`
unchanged, from one commit of TK's repository (DOSDev-Toolkit):

Commit: `a737a327841ef22ecebf3443f4c4277811382b35`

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
