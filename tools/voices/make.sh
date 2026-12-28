#!/bin/sh
# From VocalSet11.zip to the banks the choir sings with. Run in a work folder that holds the scripts of this folder and VocalSet11.zip. About 20 minutes on two cores (28.12.2026: gives the same banks as the ones used for the examples).
# needs: pip install numpy scipy numba soundfile
set -e
python3 - <<'P'
import zipfile,re,os
z=zipfile.ZipFile('VocalSet11.zip');CALM={'straight','forte','pp','messa','vibrato','vibrado','slow_forte','slow_piano'}
for i in z.infolist():
    p=i.filename.split('/')
    if p[0]!='FULL' or len(p)<5 or p[2]=='excerpts' or not re.search(r'_[aoue]\.wav$',i.filename): continue
    m=p[1].startswith('male')
    if p[3]=='belt': z.extract(i,'rawb/'+('m' if m else 'f'))
    elif p[3] in ('fast_forte','fast_piano') and i.filename[-6:]!='_e.wav': z.extract(i,'rawq')
    elif p[3] in CALM and not i.filename.endswith('_e.wav'): z.extract(i,'raw' if m else 'rawf')
P
W="s#lo=60,hi=620,n=3072#lo=140,hi=1150,n=2048#;s#2200,fs#3000,fs#"
part() { # folder, notes, bank, women?, clearness
    D="$1"; UP=$(echo "$D/" | sed 's#[^/]*/#../#g'); S="s#'../notes.pkl'#'${UP}$2.pkl'#"; [ "$4" = 1 ] && S="$W;$S"
    sed "$S" scan.py > scan_$2.py; (cd $D && python3 ${UP}scan_$2.py)
    sed "s#'raw/'#'$D/'#;s#'notes.pkl'#'$2.pkl'#;s#'bank.pkl'#'$3.pkl'#;s#r\['clear'\]<.9:#r['clear']<$5:#" bank.py > make_$3.py; python3 make_$3.py; }
part raw notes bank 0 .9
part rawf notesf bankf 1 .9
part rawb/m notesbm bankbm 0 .78
part rawb/f notesbf bankbf 1 .78
python3 moves.py
python3 quick.py   # short tones for RITUAL: find them in the quickly sung takes ...
python3 shorts.py  # ... and learn how they begin and end
