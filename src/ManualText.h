/* the offline manual of GAENSEHAUT */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "A choir of up to sixty people, out of the recordings of twenty real singers. Each of them has one voice and sings one tone at a time. When your melody goes on, each goes over to the next tone with a recording of himself singing just that step.", "" },
    { 'H', "One hand is enough", "" },
    { 'P', "Play a melody. A few people sing it softly. Go on, and more of them come in, they sing stronger, the mouths open, and the sun breaks through behind them. Stop, and it starts from the beginning.", "" },
    { 'R', "RISE", "The window in the middle. BY HAND it stays where you turn it. AS I PLAY it rises by itself, and you set how far." },
    { 'R', "Mod wheel", "lifts the rise by hand, in both modes" },
    { 'H', "FOLLOW", "" },
    { 'P', "Your left hand gives the chords, below C3 (middle C; FL Studio calls it C5). The right hand plays the melody. The choir changes when your left hand does and stops when you let go: the rhythm is yours.", "" },
    { 'R', "One finger", "the chord this key has in your song. In C: C, F and G are major, D, E and A minor, B gives the G7" },
    { 'R', "Two fingers", "a third, a fifth or a seventh, the rest is filled in. Three or more are exactly your chord, the lowest key in the bass" },
    { 'R', "CHORALE", "Plain chords, as in a hymn." },
    { 'R', "GOSPEL", "One or two fingers bring the seventh along." },
    { 'R', "CANON", "Others sing your melody again while you go on: the women two bars after you, more men after four (in a fast song four and eight). Hold two chords in turn that go together, keep to a steady time, and leave a rest now and then." },
    { 'R', "CHORDS", "How the choir lays your chord: 1 as people stand, 2 wide, 3 dark and close." },
    { 'R', "TONES SHORT", "strikes the chords too, for a rhythm" },
    { 'P', "Would you rather play the melody only? Click the display and choose The choir itself: then it finds the chords in the tempo of your song, CHORDS picks one of three rounds, and at the end it sings its Amen. In the same menu you choose where the melody begins. OFF: you hear only what you play, on all keys.", "" },
    { 'H', "KEY and SCALE", "" },
    { 'P', "Choose a KEY, and the white keys play its scale. Middle C is the root, whatever the key, and the chords are right from the first tone. With KEY on AUTO every key sounds as itself, and the choir hears the key from your chords.", "" },
    { 'H', "Clear or dark", "" },
    { 'P', "The choir sounds clear. Beside an organ like HEILANDZACK it may be too much of a good thing: click the display and choose Dark, and the highs step back.", "" },
    { 'H', "Your hands", "" },
    { 'R', "Velocity", "how strongly they sing, and how far the rise goes" },
    { 'R', "Aftertouch", "more pressure while you hold a tone, with MPE for every finger on its own" },
    { 'R', "CC 11, CC 2", "the conductor's hand: draw a curve and the whole choir follows" },
    { 'R', "Sustain pedal", "holds the keys" },
    { 'H', "The singers", "" },
    { 'P', "VocalSet: A Singing Voice Dataset, by Julia Wilkins, Prem Seetharaman, Alison Wahl and Bryan Pardo (zenodo.org/records/1442513), licence CC BY 4.0. The recordings were cut and brought to an even loudness, and run a little faster or slower to reach the keys between.", "" },
    { 'H', "Right-click", "" },
    { 'P', "On any knob: MIDI Learn and your DAW's own menu. Double-click a knob: back to its start value.", "" },
    { 0, nullptr, nullptr },   /* the end: without it the manual reads on behind the list */
};
