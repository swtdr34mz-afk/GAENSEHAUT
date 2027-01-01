# HANDOFF - GÄNSEHAUT (epic choir, real singers)

**State 1.1.2027:** 1.4 is released. Everything after it is PR #6 (branch `bound`, next 1.5, labels `test` + `hold`): a NEW ENGINE. The old one (recordings taken apart into voice and mouth, tuned for days) was judged "a kindergarten plugin, as if an organ played along", otherwise the plugin would be deleted. The prototype of the new one (`tools/real/demo3.py`, the untouched recordings) he liked. **Open:** his answer to the Windows test version; whether a Gregorian sound belongs into 1.5 (idea from a comment). Nobody here can listen: he decides by ear. Not tried: a real DAW by us, Mac by ear.
**At his OK:** remove `test`, add `mac`, mark ready, remove `hold`, push once more; then card, manual (`tools/manuals/content.py` on the homepage) and the post.

**His rules (each one cost a version)**
- A person sings ONE tone. Nothing may overlap in one throat; "like a polysynth" is the worst thing to hear.
- No organ: no parallel octave under the melody, no pedal tone or carpet below the chords, nobody locked in phase (partials 8 cents wide = a pipe, real choirs 30).
- No slide like a lap steel, no common glide. Fast melodies clear. Nothing chopped, no holes. Every key its own tone and about equally loud.
- No compressor or pumping, no jump with RISE, no crackles. The guard at the output (.89) is only a net: see `LEVEL`.
- Direct under the fingers: nearly full after about 130 ms, 10 dB down about 230 ms after letting go.
- RITUAL stays out ("church is epic and slow"). The commercial choirs he recorded are for measuring only, never in the repo, never named.

**Engine (`dsp/`, 24 kHz singers, 48 kHz church)**
- `voices.h`: the bank ("GHV2"): 347 held tones and 578 real steps of 20 singers, each with its pitch curve. `Tank::at` reads with a 12 tap sinc.
- `singer.h`: `Person`. `begin` = a new tone with its recorded beginning, `go` = on to the next tone: one of his recorded steps of that size, entered where pitch and phase fit (`fits`, 25 ms). A held tone goes over to another recording every 2 to 4 s (40 ms, same pitch and phase). Detune by LIFE (`own`, `miss`), bloom by SWELL.
- `choir.h`: lines (8 keys, 7 chord voices, 2 canon), `place` (who sings a key: women from G2 up, men below), `wants` (how many, by RISE and CROWD), `staff`, `to` (the melody goes on), `voicing` (chords), `lead` (FOLLOW). Loudness: 1 / root of the number of people, +.1 dB per semitone, RISE 4.8 dB; their stronger recordings (`Wish::loud`) add about 2.5.
- `church.h`: a straight sound and early walls for 9 places (tables from a calculated church, `tools/real/room.py`, `taps.py`), then `hall.h`. `follow.h`, `lefthand.h`, `rounds.h`, `scales.h`: when and which chord, unchanged and accepted.
- Real tones exist from B1/C2 to F3 (men) and C3 to F4 (women), C3 = middle C; beyond that they run faster or slower, at most 7.5 semitones down.

**Bank:** `tools/real/`: `clean.py`, `moves2.py`, `hiss.py` find good held tones and steps in VocalSet, `pack2.py OUTDIR` evens out slow swells (`even`, by three quarters, steps end to end) and writes `res/voices`. Needs the raw recordings (`VocalSet11.zip`, on the owner's computer, folder GAENSEHAUT on the desktop; unpack to `raw/` men, `rawf/` women).
**Measured against two commercial choirs on the same notes:** width 27 to 29 cents (31 / 38), flutter 2.0 1.4 1.2 (2.0 1.4 1.2), colour within 2 dB up to 4 kHz, both sides equally different.
**Test:** `cmake -B build -G Ninja -DGA_TOOLS=ON -DGA_JUCE_DIR=...`, target `ga_test`, `xvfb-run -a ga_test shots` (also pictures), `ga_test torture SECONDS SEED`, `ga_test OUT.wav play PRESET EVENTS SECONDS`. `StandardTest` with `-DSWTD_STANDARD=ON`.
**Pictures:** push to `art/...` renders the panel in shares (Blender), then `tools/design/assets.py` makes `res/gui`. Push to `paint/...` measures the paint time on Windows (goal below 16 ms).
**Source:** VocalSet 1.1 (zenodo 1442513, CC BY 4.0: name the authors in plugin and manual).

- Panel, ACCEPTED (1500 x 1000): above the picture of the choir, below the choir book as the board (leather, gold tooling), knobs with amber stones, a pearl as pointer, rays as scale; the rose window is the big control RISE and lights up window by window. The NAME is lettering no. 3 of four: Uncial Antiqua, raised gold (decided 28.12.2026). No secret mode. No revealing pictures.
- Light behind the choir, ACCEPTED (stills `docs/light0-2.jpg`), out of HIS three pictures `res/design/choir0.png` (no rays), `choir1.png` (some sun), `choir2.png` (full light): a part of the choir (men alone) = 0; women and men = 1; ALL together = 2 and it shimmers divinely. First try, only darkening one picture, was rejected. `src/Light.h` computes it on its own thread: the DIFFERENCES of the pictures are the light, they grow from the window into the room, moved by slowly turning rays; gold dust. s follows what really sounds, about 3 s in, 4 s out.
