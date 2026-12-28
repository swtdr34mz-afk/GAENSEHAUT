# HANDOFF - GÄNSEHAUT (epic choir, real singers)

**State 28.12.2026:** example 1 was "has something, but too synthetic". Example 2 (singers rebuilt): "sounds cool", but the end too artificial, like an oboe; wants throats that press the tone out. Example 3 (pressed voices for the loud end): it hissed. Example 4 (hiss taken out) is with the owner, no verdict yet. No plugin code, no workflows. Nothing is built before the sound is accepted.
**Next:** verdict on example 4. If yes: workflows for build and auto-merge on `main` first, then engine in C++, then the panel. First release must be 1.0.

**Wishes of the owner**
- Something special in it: an accompaniment by itself, like the left hand of WINDBEUTEL, and something epic.
- Proposed, not yet confirmed: GEFOLGE (you play the melody with one hand, the choir follows: CHORAL, RITUAL, KANON, off; fixed rounds with a cadence in the chosen key, never a new chord for every tone) and AUFSTIEG (few men humming at first, then more singers, basses below, women above, mouths open from Mm over Oh to Ah, the hall grows; by itself or by one big control).
- Dark and deep, nothing shrill. One listening example at a time, with single and bound tones. Never send the original recordings.

**Sound** (`tools/voices/`)
- Source: VocalSet 1.1 (`VocalSet11.zip`, zenodo 1442513, CC BY 4.0: name the authors in plugin and manual). 11 men, 9 women; male8, male4 and male10 are the basses, deepest tone F2. Not in the repo; unpack to `raw/` (men) and `rawf/` (women).
- `scan.py` finds held notes, `bank.py` makes each perfectly level in pitch and splits it into voice (flat residual) and mouth (envelope). The voice is resampled to any pitch, the mouth stands still: deep tones stay human. Women: the same scripts with a pitch range of 140 to 1150 Hz and window 2048.
- `moves.py` takes 4100 real note changes and 300 real beginnings (pitch and strength) from the slow scales.
- `choir2.py` was example 2 (`choir.py`: only its bank and helpers are still used): every singer keeps the vibrato and unrest of his own recording (`excite` gives it back in step), begins and binds with a real `move`, swells after the beginning, has the mouth of one to three real tones instead of an average. `demo2.py` is example 2, `master.py` mixes and measures.
- Learnt: made-up vibrato on levelled voices sounds synthetic; "Ah" of a dark choir lies between Oh and Ah (`open` about .6), with a hole at 1.4 kHz; without air above 4 kHz it is dead; left and right must stay related in the highs; everybody breathing at the same bar tears holes.
- `choir4.py` is the present choir (`demo4.py` = example 4): a third strength of voice, pressed, from the `belt` takes of VocalSet (unpack to `rawb/m`, `rawb/f`; scan and bank as before, accept clearness from 0.78: rough tones are wanted). It comes in above 60 % strength, each singer with his own will to press; vowel opens a little more, the false folds rub along at half or a third of the pitch, uneven (`rough.py` keeps it near the range of the real singers).
- Learnt: humps at 1 and 2.8 kHz with a hole between them sound like an oboe; pressed voices fill the hole at 1.4 kHz.
- `clean.py` takes the hiss out of the recordings (above 3 kHz only what repeats from period to period stays); `hiss.py` measures it. Learnt: no fast random trembling of the strength (300 Hz) as roughness, it is heard as hiss; above 7 kHz the recordings hold almost only noise, do not lift it, 70 voices add it up.
