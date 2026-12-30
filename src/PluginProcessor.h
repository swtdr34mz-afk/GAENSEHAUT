/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <thread>
#include "Voices.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace gp {
enum Param { MEN, WOMEN, CROWD, MOUTH, PRESS, SWELL, LIFE, NAVE, SIZE, VOL, RISE, FOLLOW, HOW, OCT, TONES, LEGATO, SONG, LEVEL, MPE, KEY, KIND, AUTO, SPLIT, COLOUR, NPARAM };
enum { F_OFF, F_CHORALE, F_GOSPEL, F_CANON };
inline bool isSwitch(int p) { return p == LEGATO || p == MPE; }
inline bool isChoice(int p) { return p >= FOLLOW && p != SPLIT; }
inline bool ofTheSound(int p) { return p != VOL && p < SONG; }      /* the volume, the key, the round of chords and MPE belong to the piece, not to the sound */
juce::String shownAs(int param, float value);
const char *toneName(int k);
struct Def { const char *id, *name; float lo, hi, def; };
/* the start values: the accepted listening example */
inline const Def DEF[NPARAM] = {
    { "men", "MEN", 0, 1, .80f }, { "women", "WOMEN", 0, 1, .55f }, { "crowd", "CROWD", 0, 1, .70f }, { "mouth", "MOUTH", 0, 1, .62f }, { "press", "PRESS", 0, 1, .36f }, { "swell", "SWELL", 0, 1, .45f }, { "life", "LIFE", 0, 1, .52f },
    { "nave", "NAVE", 0, 1, .60f }, { "size", "SIZE", 0, 1, .72f }, { "vol", "VOLUME", -30, 12, 0 }, { "rise", "RISE", 0, 1, 1 },
    { "follow", "FOLLOW", 0, 3, 1 }, { "how", "RISE MODE", 0, 1, 1 }, { "oct", "OCTAVE", 0, 1, 0 }, { "tones", "TONES", 0, 1, 0 }, { "legato", "LEGATO", 0, 1, 1 },
    { "song", "CHORDS", 0, 2, 0 }, { "level", "LEVEL", 0, 2, 1 }, { "mpe", "MPE", 0, 1, 0 }, { "key", "KEY", 0, 12, 0 }, { "kind", "SCALE", 0, scales::NSCALES - 1, 0 },
    { "auto", "CHORDS FROM", 0, 1, 0 }, { "split", "MELODY FROM", 36, 84, 60 }, { "colour", "SOUND", 0, 1, 0 } };      /* who gives the chords for FOLLOW: the left hand below the split, or the choir itself */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };      /* what is not named is the start value */
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        /* slow and wide: everybody, open mouths, a big church */
        { "LAST AMEN", { { FOLLOW, F_GOSPEL }, { WOMEN, .66f }, { MOUTH, .72f }, { PRESS, .42f }, { SWELL, .55f }, { LIFE, .56f }, { NAVE, .68f }, { SIZE, .80f } } },
        /* chords, slow, mouths almost closed: everybody at once, but as if far behind the altar */
        { "BEFORE DAWN", { { FOLLOW, F_OFF }, { HOW, 0 }, { RISE, .62f }, { MEN, .70f }, { WOMEN, .74f }, { MOUTH, .30f }, { PRESS, .10f }, { SWELL, .80f }, { LIFE, .60f }, { NAVE, .82f }, { SIZE, .86f }, { LEGATO, 0 } } },
        /* only the deep ones, an octave lower: bass lines */
        { "CRYPT MONKS", { { FOLLOW, F_OFF }, { HOW, 0 }, { RISE, .55f }, { MEN, .92f }, { WOMEN, 0 }, { CROWD, .80f }, { MOUTH, .52f }, { PRESS, .44f }, { SWELL, .36f }, { LIFE, .46f }, { NAVE, .56f }, { SIZE, .60f }, { OCT, 1 } } } };
    return p;
}
}
class ChoirProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    ChoirProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GAENSEHAUT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)gp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? gp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    void sound(const float *v);                          /* a whole sound: everything that is `ofTheSound` */
    /* for the picture */
    std::atomic<float> wheelShown { 0 };                 /* the mod wheel, it lifts the rise */
    /* RISE means two things: BY HAND where the window stands, AS I PLAY how far it may go. Each keeps its own value; the switch hands over here. To BY HAND it stays where the choir is at this moment, and in silence it takes what the hand had last */
    float otherRise[2] = { .40f, 1 };
    float riseFor(int how) { const int was = whole(gp::HOW); if (how == was) return value(gp::RISE); otherRise[was] = value(gp::RISE); return how == 0 && risen() > .12f ? risen() : otherRise[how]; }
    float risen() const { return riseShown.load(); }     /* where the rise is now, 0..1 */
    float light() const { return lightShown.load(); }    /* 0: a part of the choir, 1: women and men, 2: all together */
    float loud() const { return loudShown.load(); }
    int singers() const { return singersShown.load(); }
    int heardKey() const { return keyShown.load(); }     /* the key FOLLOW hears, -1: none yet */
    int chordNow() const { return chordShown.load(); }   /* the root of the chord under the melody, -1: none */
    int beat() const { return blocks.load(); }
    bool loaded() const { return voices->there(); }
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    juce::SharedResourcePointer<Voices> voices;
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void press(int note, float vel, int ch); void lift(int note); void silence(); void more(); void controls();
    int mapping() const { return value(gp::KEY) < .5f ? scales::OFF : scales::WHITE; }      /* a key has been chosen: the white keys are its scale */
    swtd::Tuning tuning; std::unique_ptr<gh::Choir> choir; bool made = false; gh::Guard guard;
    struct Held { bool down = false, waits = false, low = false; int engine = 0; } held[128];
    /* the choir works at 48 kHz; what the host wants is read from its sound with a 32 point filter */
    std::vector<float> ring[2]; juce::int64 wrote = 0; double readAt = 0, stepBy = 1; std::vector<float> sincs; bool same = true, pedal = false; int asleep = 1 << 20;
    float cc2 = 1, cc11 = 1, vol = 1, lightNow = 0; double songPpq = 0;
    juce::RangedAudioParameter *params[gp::NPARAM] {}; std::atomic<float> *raw[gp::NPARAM] {};
    float lastRise = 0; int lastHow = -1;
    std::atomic<float> riseShown { 0 }, lightShown { 0 }, loudShown { 0 }; std::atomic<int> singersShown { 0 }, keyShown { -1 }, chordShown { -1 }, blocks { 0 };
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChoirProcessor)
};
