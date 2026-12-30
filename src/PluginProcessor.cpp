/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace gp;
namespace { constexpr int RING = 8192, TAP = 32, PHASE = 512; }

const char *gp::toneName(int k) { static const char *n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return n[((k % 12) + 12) % 12]; }
juce::String gp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v); auto of = [i](std::initializer_list<const char *> n) { return juce::String(*(n.begin() + juce::jlimit(0, (int)n.size() - 1, i))); };
    switch (p) {
        case FOLLOW: return of({ "OFF", "CHORALE", "GOSPEL", "CANON" }); case HOW: return of({ "BY HAND", "AS I PLAY" }); case OCT: return of({ "0", "-1" }); case TONES: return of({ "LONG", "SHORT" }); case LEGATO: case MPE: return of({ "OFF", "ON" });
        case SONG: return of({ "1", "2", "3" }); case LEVEL: return of({ "SOFT", "MEDIUM", "LOUD" }); case KEY: return i <= 0 ? "AUTO" : toneName(i - 1); case KIND: return scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, i)].name;
        case AUTO: return of({ "LEFT HAND", "THE CHOIR" }); case COLOUR: return of({ "CLEAR", "DARK" }); case SPLIT: return juce::String(toneName(i)) + juce::String(i / 12 - 2);
        case VOL: return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB"; default: return juce::String(juce::roundToInt(v * 100)); }
}
juce::AudioProcessorValueTreeState::ParameterLayout ChoirProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, p == SPLIT ? juce::NormalisableRange<float>(d.lo, d.hi, 1.0f) : juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { if (p == SPLIT) { for (int i = 36; i <= 84; i++) if (shownAs(SPLIT, (float)i).equalsIgnoreCase(t.trim())) return (float)i; return t.getFloatValue(); } return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
ChoirProcessor::ChoirProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "GAENSEHAUT", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
}
bool ChoirProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void ChoirProcessor::prepareToPlay(double sr, int)
{
    made = false; choir = std::make_unique<gh::Choir>(); choir->p.reserve(gh::Choir::MAXP); choir->gallery.prepare(); choir->nave.prepare(3.8f); same = std::abs(sr - 48000.0) < .5; stepBy = 48000.0 / sr; for (auto &r : ring) r.assign(RING, 0.f); wrote = 0; readAt = 0; if (voices->there()) { controls(); choir->prepare(&voices->tank); made = true; }
    const double cut = juce::jmin(1.0, sr / 48000.0) * .94; sincs.assign((PHASE + 1) * TAP, 0.f);
    for (int p = 0; p <= PHASE; p++) { double sum = 0; for (int t = 0; t < TAP; t++) { const double x = t - (TAP / 2 - 1) - (double)p / PHASE, y = juce::MathConstants<double>::pi * x * cut, w = .5 + .5 * std::cos(juce::MathConstants<double>::pi * juce::jlimit(-1.0, 1.0, x / (TAP / 2))); const double v = (std::abs(y) < 1e-9 ? 1.0 : std::sin(y) / y) * w; sincs[(size_t)(p * TAP + t)] = (float)v; sum += v; } for (int t = 0; t < TAP; t++) sincs[(size_t)(p * TAP + t)] /= (float)sum; }
    for (auto &h : held) h = {}; pedal = false; cc2 = cc11 = 1; guard.prepare((float)sr, .74f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); asleep = 1 << 20; lightNow = 0; songPpq = 0;
    setLatencySamples((int)(sr * .002) + (same ? 0 : (int)(TAP / 2 / stepBy)));
}
void ChoirProcessor::controls()
{
    auto &c = *choir; auto &s = c.s; s.men = value(MEN); s.women = value(WOMEN); s.crowd = value(CROWD); s.mouth = value(MOUTH); s.press = value(PRESS); s.swell = value(SWELL); s.life = value(LIFE); s.nave = value(NAVE); s.size = value(SIZE); { const float r = value(RISE); const int h = whole(HOW); if ((r != lastRise || h != lastHow) && lastHow >= 0) { c.wheel = 0; wheelShown = 0; } lastRise = r; lastHow = h; }      /* what was moved last counts: a wheel or strip that stands high must not hold the window up */
    s.rise = value(RISE); s.asIPlay = whole(HOW) == 1; s.follow = whole(FOLLOW); s.hand = whole(AUTO) == 0; s.hold = pedal; s.octave = whole(OCT); s.dark = whole(COLOUR) == 1; s.brief = whole(TONES) == 1; s.legato = value(LEGATO) > .5f; s.song = whole(SONG); s.level = whole(LEVEL); s.fixed = whole(KEY); s.scale = whole(KIND);
    s.expr += (juce::jlimit(0.f, 1.f, cc2 * cc11) - s.expr) * .10f; for (int k = 0; k < 128; k++) c.tuned[k] = tuning.connected() ? tuning.semis[k] : 0.f;
}
/* 128 more samples of the choir */
void ChoirProcessor::more()
{
    float L[gh::Choir::B], R[gh::Choir::B]; const bool any = made && (choir->active() > 0 || choir->singers() > 0 || choir->follow.going || choir->follow.left.keys() > 0); if (any) asleep = 0; else if (asleep < 1 << 20) asleep++;
    if (!made || asleep > 375 * 14) { std::fill(L, L + gh::Choir::B, 0.f); std::fill(R, R + gh::Choir::B, 0.f); if (made) { controls(); if (choir->song.runs) choir->song.ppq += gh::DT * choir->song.bpm / 60; choir->idle += gh::DT; if (choir->s.asIPlay) choir->rise = .06f; else choir->rise = choir->s.rise; } }
    else { controls(); choir->render(L, R); }
    bool bad = false; for (int i = 0; i < gh::Choir::B; i++) { const auto k = (size_t)((wrote + i) & (RING - 1)); if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { bad = true; L[i] = R[i] = 0; } ring[0][k] = L[i]; ring[1][k] = R[i]; } wrote += gh::Choir::B; if (bad) silence();
    /* the light behind them: a part of the choir 0, women and men 1, all together 2 */
    if (made) { const auto &c = *choir; /* it follows RISE and who is let in (MEN, WOMEN, CROWD), not how loud somebody happens to sing at this moment: that flickered with every tone */
        const float both = gh::smo(.04f, .25f, juce::jmin(c.s.men, c.s.women)), crowd = gh::smo(.30f, .60f, c.s.crowd); const float to = both * (gh::smo(.22f, .55f, c.rise) + crowd * gh::smo(.55f, .92f, c.rise)); lightNow += (to - lightNow) * (1 - std::exp(-gh::DT / (to > lightNow ? 1.1f : 1.5f))); lightShown = lightNow; riseShown = c.rise; singersShown = asleep > 0 ? 0 : c.singers(); keyShown = c.follow.key; chordShown = c.follow.now.root; }
}
void ChoirProcessor::silence() { if (made) choir->silence(); for (auto &h : held) h = {}; }
void ChoirProcessor::press(int n, float vel, int ch)
{
    auto &h = held[n]; if (h.down || h.waits) lift(n); if (tuning.skips(n)) return; const bool low = whole(AUTO) == 0 && whole(FOLLOW) != F_OFF && n < whole(SPLIT); const int tonic = juce::jmax(0, whole(KEY) - 1); auto t = scales::map(n, mapping(), whole(KIND), tonic);
    if (low) { if (!t.on) { t = scales::map(n - 1, mapping(), whole(KIND), tonic); t.key++; } h = { true, false, true, juce::jlimit(0, 127, t.key) }; if (made) choir->lowOn(h.engine, vel); return; }      /* the left hand: a chord. A black key is one there too, a borrowed one */
    if (!t.on) return;      /* not in the scale: silent */
    h = { true, false, false, juce::jlimit(24, 96, t.key) }; if (made) choir->noteOn(h.engine, vel, ch);
}
void ChoirProcessor::lift(int n) { auto &h = held[n]; h.down = h.waits = false; for (int k = 0; k < 128; k++) if (k != n && (held[k].down || held[k].waits) && held[k].low == h.low && held[k].engine == h.engine) return; if (made) { if (h.low) choir->lowOff(h.engine); else choir->noteOff(h.engine); } }
void ChoirProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (own && made) choir->push[ch] = 0; press(m.getNoteNumber(), m.getFloatVelocity(), own ? ch : 1); }
    else if (m.isNoteOff()) { auto &h = held[m.getNoteNumber()]; if (!h.down) return; if (pedal) { h.down = false; h.waits = true; } else lift(m.getNoteNumber()); }
    else if (m.isAllSoundOff()) silence();
    else if (m.isAllNotesOff()) { for (int n = 0; n < 128; n++) if (held[n].down || held[n].waits) lift(n); if (made) choir->allOff(); }
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) { case 1: if (made) choir->wheel = x; wheelShown = x; break; case 2: cc2 = x; break; case 11: cc11 = x; break; case 64: pedal = x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (held[n].waits) lift(n); break;
        case 121: if (own) { if (made) choir->bend[ch] = choir->push[ch] = 0; break; } pedal = false; for (int n = 0; n < 128; n++) if (held[n].waits) lift(n); wheelShown = 0; cc2 = cc11 = 1; if (made) choir->wheel = choir->bendAll = choir->pushAll = 0; break;      /* all controllers back: the pedal is up, the wheel down */
        default: break; } }
    else if (made) {
        if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) choir->bend[ch] = 48 * x; else choir->bendAll = 2 * x; }
        else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) choir->push[ch] = x; else choir->pushAll = x; }
        else if (m.isAftertouch()) choir->pushAll = (float)m.getAfterTouchValue() / 127.f; }
}
void ChoirProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (choir == nullptr) { buf.clear(); return; } ++blocks; tuning.update(); if (isNonRealtime() && !loaded()) voices->wait(60000);
    if (!made && loaded()) { controls(); choir->prepare(&voices->tank); made = true; }      /* (its memory was taken in prepareToPlay) */
    controls();      /* before the notes of this block: the first one already belongs to what was just chosen */
    if (auto *h = getPlayHead()) if (auto at = h->getPosition()) {      /* where the song is */
        auto &g = choir->song; g.bpm = juce::jlimit(20.0, 400.0, at->getBpm().orFallback(120.0)); g.runs = at->getIsPlaying() && at->getPpqPosition().hasValue(); if (g.runs) { const double ahead = (double)(wrote - (juce::int64)readAt) / 48000 * g.bpm / 60; g.ppq = at->getPpqPosition().orFallback(0.0) + ahead; g.bar = at->getPpqPositionOfLastBarStart().orFallback(0.0); }
        const auto sig = at->getTimeSignature().orFallback(juce::AudioPlayHead::TimeSignature { 4, 4 }); g.beats = sig.denominator > 0 && sig.numerator * 4 % sig.denominator == 0 ? sig.numerator * 4 / sig.denominator : 0; }
    float *l = buf.getNumChannels() > 0 ? buf.getWritePointer(0) : nullptr, *r = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr; if (l == nullptr) return; const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), kv = 1 - std::exp(-1.f / (.02f * (float)getSampleRate())); float most = 0;
    auto out = [&](int from, int till) {
        for (int i = from; i < till; i++) {
            float x, y; const auto k = (juce::int64)readAt; if (same) { while (wrote <= k) more(); x = ring[0][(size_t)(k & (RING - 1))]; y = ring[1][(size_t)(k & (RING - 1))]; readAt += 1; }
            else { while (wrote <= k + TAP) more(); const double f = (readAt - (double)k) * PHASE; const int p = (int)f; const float w = (float)(f - p); const float *a = &sincs[(size_t)(p * TAP)], *b = p < PHASE ? a + TAP : a; x = y = 0; for (int t = 0; t < TAP; t++) { const float c = a[t] + w * (b[t] - a[t]); const auto q = (size_t)((k + t) & (RING - 1)); x += c * ring[0][q]; y += c * ring[1][q]; } readAt += stepBy; }
            vol += (to - vol) * kv; x *= vol; y *= vol; guard.run(x, y); auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; }; x = safe(x); y = safe(y); most = juce::jmax(most, std::abs(x), std::abs(y)); if (r != nullptr) { l[i] = x; r[i] = y; } else l[i] = .5f * (x + y); } };
    int pos = 0; for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n); for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n); loudShown = juce::jlimit(0.f, 1.f, std::pow(most / juce::jmax(.05f, vol) * 2.4f, .6f));
}
void ChoirProcessor::sound(const float *v) { otherRise[0] = .40f; otherRise[1] = 1; for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p])); }
void ChoirProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    const auto &q = presets()[(size_t)i]; float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : q.set) v[s.p] = s.v;
    sound(v); program = i; setUserName({});
}
void ChoirProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("riseHand", otherRise[0], nullptr); st.setProperty("riseTop", otherRise[1], nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void ChoirProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); otherRise[0] = (float)(double)t.getProperty("riseHand", .40); otherRise[1] = (float)(double)t.getProperty("riseTop", 1.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this);
        if (t.getChildWithProperty("id", DEF[FOLLOW].id).isValid() && !t.getChildWithProperty("id", DEF[AUTO].id).isValid()) { juce::ValueTree a("PARAM"); a.setProperty("id", DEF[AUTO].id, nullptr); a.setProperty("value", 1.0, nullptr); t.appendChild(a, nullptr); }      /* a project from 1.0 or 1.1 goes on as it was made: the choir finds the chords itself */
        apvts.replaceState(t); }
}
juce::AudioProcessorEditor *ChoirProcessor::createEditor() { return new ChoirEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new ChoirProcessor(); }
