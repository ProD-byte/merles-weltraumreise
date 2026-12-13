#!/bin/bash
# Baut MERLE2.EXE (DJGPP, CWSDPMI eingebaut) nach dist/, die PC-Vorschau werkzeug/pcshot.exe,
# das Dave-Box-Paket (dist/DAVEBOX) und dist/MERLE2.ZIP.
set -e
cd "$(dirname "$0")"
PY=${PY:-python}
$PY werkzeug/sprites.py
$PY werkzeug/texte.py
[ -f daten/MUSIK10.RAW ] && [ daten/MUSIK10.RAW -nt werkzeug/musik.py ] || $PY werkzeug/musik.py
[ -f daten/MUSIK11.RAW ] && [ daten/MUSIK11.RAW -nt werkzeug/outro_text.py ] && [ -f src/gen_outro.h ] || $PY werkzeug/outro_text.py
DJ=/d/Projekte/_werkzeuge/djgpp/djgpp
export PATH=$DJ/bin:$DJ/i586-pc-msdosdjgpp/bin:$PATH
mkdir -p dist
i586-pc-msdosdjgpp-gcc -O2 -march=i586 -ffast-math -Wall -Wno-unused-function \
    src/dosmain.c src/spiel.c -o dist/merle2_raw.exe -lm
i586-pc-msdosdjgpp-strip dist/merle2_raw.exe
(cd dist && exe2coff merle2_raw.exe && cat /d/Projekte/_werkzeuge/cwsdpmi/bin/CWSDSTUB.EXE merle2_raw > MERLE2.EXE && rm -f merle2_raw merle2_raw.exe)
cp daten/MUSIK*.RAW dist/
mkdir -p daten/sprache; cp daten/sprache/SPR*.RAW daten/sprache/SPR*.LIP dist/ 2>/dev/null || true
PATH=/d/Projekte/_werkzeuge/msys64/ucrt64/bin:$PATH gcc -O2 -Wall -Wno-unused-function src/spiel.c src/pcshot.c -o werkzeug/pcshot.exe -lm
$PY werkzeug/schachtel.py
$PY -c "open('dist/LIESMICH.TXT','wb').write(open('werkzeug/liesmich.txt','rb').read().replace(b'\r',b'').replace(b'\n',b'\r\n'))"
(cd dist && rm -f MERLE2.ZIP && $PY -c "import zipfile,glob;z=zipfile.ZipFile('MERLE2.ZIP','w',zipfile.ZIP_DEFLATED);[z.write(f,'MERLE2/'+f) for f in ['MERLE2.EXE','LIESMICH.TXT']+glob.glob('MUSIK*.RAW')+glob.glob('SPR*.*')+glob.glob('DAVEBOX/*')]")
ls -la dist
