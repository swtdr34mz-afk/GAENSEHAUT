# HANDOFF - GÄNSEHAUT (epic choir, real singers)

**State 28.12.2026:** listening example 1 is with the owner, no verdict yet. No plugin code, no workflows. Nothing is built before the sound is accepted.
**Next:** verdict on example 1. If yes: workflows for build and auto-merge on `main` first, then engine in C++, then the panel. First release must be 1.0.

**Wishes of the owner**
- Something special in it: an accompaniment by itself, like the left hand of WINDBEUTEL, and something epic.
- Proposed, not yet confirmed: GEFOLGE (you play the melody with one hand, the choir follows: CHORAL, RITUAL, KANON, off; fixed rounds with a cadence in the chosen key, never a new chord for every tone) and AUFSTIEG (few men humming at first, then more singers, basses below, women above, mouths open from Mm over Oh to Ah, the hall grows; by itself or by one big control).
- Dark and deep, nothing shrill. One listening example at a time, with single and bound tones. Never send the original recordings.

**Sound** (`tools/voices/`)
- Source: VocalSet 1.1 (`VocalSet11.zip`, zenodo 1442513, CC BY 4.0: name the authors in plugin and manual). 11 men, 9 women; male8, male4 and male10 are the basses, deepest tone F2. Not in the repo; unpack to `raw/` (men) and `rawf/` (women).
- `scan.py` finds held notes, `bank.py` makes each perfectly level in pitch and splits it into voice (flat residual) and mouth (envelope). The voice is resampled to any pitch, the mouth stands still: deep tones stay human. Women: the same scripts with a pitch range of 140 to 1150 Hz and window 2048.
- `choir.py`: `person()` = one singer (own timing, pitch, vibrato, breath; glides between bound tones; six mouths from hum to Ah, each soft and loud), `Stage` = place and hall. `demo1.py` is example 1 (88 singers), `master.py` mixes and measures.
- Learnt: everybody breathing at the same bar tears holes, so everyone breathes when he needs to; the singers' formant (2 to 3.3 kHz) is lowered by 7 dB.
