# HANDOFF - GÄNSEHAUT (epic choir, real singers)

**State 28.12.2026:** example 1 was "has something, but too synthetic". Example 2 (singers rebuilt): "sounds cool", but the end too artificial, like an oboe; wants throats that press the tone out. Example 3 (pressed voices for the loud end): it hissed. Example 4: metallic whisper on the right when loud, high mids hurt, deep voices flutter wet, too much. Example 5 (gentle, in the church of HEILANDZACK, second half together with its organ) is with the owner, no verdict yet. No plugin code, no workflows. Nothing is built before the sound is accepted.
**Next:** verdict on example 5. If yes: workflows for build and auto-merge on `main` first, then engine in C++, then the panel. First release must be 1.0.

**Wishes of the owner**
- Something special in it: an accompaniment by itself, like the left hand of WINDBEUTEL, and something epic.
- Proposed, not yet confirmed: GEFOLGE (you play the melody with one hand, the choir follows: CHORAL, RITUAL, KANON, off; fixed rounds with a cadence in the chosen key, never a new chord for every tone) and AUFSTIEG (few men humming at first, then more singers, basses below, women above, mouths open from Mm over Oh to Ah, the hall grows; by itself or by one big control).
- **The choir and HEILANDZACK must sit together as if in one church: the same room, the same compact bass, the same gentle highs.** High mids (1.5 to 4 kHz) must never hurt: soft on the ears is a hard rule. No wet flutter of the vocal cords in deep voices.
- Dark and deep, nothing shrill. One listening example at a time, with single and bound tones. Never send the original recordings.

**Sound** (`tools/voices/`)
- Source: VocalSet 1.1 (`VocalSet11.zip`, zenodo 1442513, CC BY 4.0: name the authors in plugin and manual). 11 men, 9 women; male8, male4 and male10 are the basses, deepest tone F2. Not in the repo; unpack to `raw/` (men) and `rawf/` (women).
- `scan.py` finds held notes, `bank.py` makes each perfectly level in pitch and splits it into voice (flat residual) and mouth (envelope). The voice is resampled to any pitch, the mouth stands still: deep tones stay human. Women: the same scripts with a pitch range of 140 to 1150 Hz and window 2048.
- `moves.py` takes 4100 real note changes and 300 real beginnings (pitch and strength) from the slow scales.
- `choir2.py` was example 2 (`choir.py`: only its bank and helpers are still used): every singer keeps the vibrato and unrest of his own recording (`excite` gives it back in step), begins and binds with a real `move`, swells after the beginning, has the mouth of one to three real tones instead of an average. `demo2.py` is example 2, `master.py` mixes and measures.
- Learnt: made-up vibrato on levelled voices sounds synthetic; "Ah" of a dark choir lies between Oh and Ah (`open` about .6), with a hole at 1.4 kHz; without air above 4 kHz it is dead; left and right must stay related in the highs; everybody breathing at the same bar tears holes.
- `choir5.py` is the present choir, `demo5.py` renders example 5, `church.py OUT.wav` puts it into the church and the organ beside it. Pressed voices (`belt` takes, unpack to `rawb/m`, `rawb/f`; scan and bank as before) give only their mouths, by half; no made-up roughness, no trembling, no pitch jitter.
- Gentle: `GENTLE` for all, `DEEP` for the basses (hardly anything above 1.5 kHz); `smear` spreads the strokes of deep vocal cords over 9 ms, that takes the flutter away.
- Compact bass: one man of every low line carries everything below 150 Hz, straight, in the middle (`GROUND`, `share`); the others sing above it. `carpet` keeps that ground equally strong on every key; in the plugin better per key, like the pipes of HEILANDZACK (`Church::answer`).
- Church: `nave.cpp` runs the late sound of HEILANDZACK's BREATH (its `dsp` copied to `hzdsp`, delays moving a little faster: `.50f + .093f * i`), straight and first walls come from `Gallery`: nine places, each with its own first reflections. One pair of fixed reflections for all made standing lines on one side only (1754 Hz on the right).
