@ECHO OFF
REM DX, the DOSDev file inspector: built in DOS, with DJGPP (in the Workbench).
REM Makes BUILD\DX.EXE, where the Linux build puts it. The source files are
REM listed in FILES.RSP, which GCC reads (@FILES.RSP): a DOS command line
REM holds 126 characters, and that is not enough for every name.
IF NOT EXIST BUILD\NUL MKDIR BUILD
gcc -Wall -O2 -g -Itk -Idl -o BUILD\DX.EXE -x c @FILES.RSP
