/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
/* The choir in the light of the cathedral, before it its book: leather, gold, knobs with amber stones, and in the middle the rose window, the one big control. Its panes light up as far as the choir has
 * risen, and when all of them sing together the sun breaks through behind them. Everything is rendered (tools/design). */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "Places.h"
#include "Light.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace ga_ui {
class Panel;
/* one light: cut out of the lit picture, laid over the dark one, as strong as it shines */
struct Lamp { juce::Image light; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; bool towards(float to, float dt, float up, float down); };
class Turned : public juce::Component      /* what is turned: the knobs and the rose */
{
public:
    Turned(Panel &p, int param);
    void mouseDown(const juce::MouseEvent &) override; void mouseDrag(const juce::MouseEvent &) override; void mouseUp(const juce::MouseEvent &) override; void mouseDoubleClick(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; void mouseEnter(const juce::MouseEvent &) override; void mouseExit(const juce::MouseEvent &) override;
    const int param; bool open = false; double touched = -1e9;
protected:
    Panel &panel; float start = 0; swtd::Grip grip;
};
class Control : public Turned      /* a knob, and the golden rays around it, alight as far as it is turned */
{
public:
    static constexpr int SIDE = 106;
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    float drawn = -1;
private:
    void make(float value); const int index; juce::Image body; double madeFor = 0;
};
class Rose : public Turned      /* RISE */
{
public:
    explicit Rose(Panel &p);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void fit(double px); void step(float dt); float shown = -1;
private:
    void make(float v); static float level(const places::Window &, float v);
    pics::Rgb dark, lit; std::vector<uint8_t> index; juce::Image disc, halo; float now = 0, all = 0; bool learning = false;
};
class Word : public juce::Component         /* one of the words glows */
{
public:
    Word(Panel &p, const places::Sign &w);
    bool hitTest(int x, int) override { return x >= 5 && x < getWidth() - 5; }      /* (the light reaches further than the word) */
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt); bool on() const; const places::Sign at; Lamp lamp;
private:
    Panel &panel;
};
class Stone : public juce::Component         /* LEGATO, MPE: a small amber lamp */
{
public:
    Stone(Panel &p, const places::Sign &w);
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt); bool on() const; const places::Sign at; Lamp lamp;
private:
    Panel &panel;
};
class Slot : public juce::Component      /* under glass: the key, and its scale. A click opens the list */
{
public:
    Slot(Panel &p, int param, const float *box);
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(); juce::String text() const; float level() const; const int param;
private:
    juce::String seen; float lit = -1; Panel &panel;
};
class Scene : public juce::Component, private juce::Thread      /* the picture; the light is worked out on a thread of its own */
{
public:
    explicit Scene(Panel &p);
    ~Scene() override { stopThread(4000); }
    void paint(juce::Graphics &) override; void step(float dt); void fit(double px); void now(float s, float t); bool there() const { return canvas.isValid(); }
    float sun = 0, time = 3;
private:
    void run() override; void show();
    Panel &panel; juce::CriticalSection lock; light::Layers layers; double have = 0; std::atomic<double> want { 0 }; std::vector<uint32_t> buffer; int bw = 0, bh = 0; std::atomic<bool> ready { false }, asked { false }; std::atomic<float> wantSun { 0 }, wantTime { 0 }; juce::Image canvas; float lastSun = -1; int beatSeen = -1; float quiet = 0, since = 0, flow = 0;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 1000;
    explicit Panel(ChoirProcessor &);
    void paint(juce::Graphics &) override; void paintOverChildren(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override;
    void step(int dir); void askName(); juce::String at(juce::Point<int>) const; juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale); static std::vector<szoom::Section> sections();
    int risenSeen = -1; void show(int p); void say(const juce::String &t, double ms = 1300); int shownNow() const { return shown; } void choose(int param, int v); void chooseScale(int v); void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float level, float most = 1e6f) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    const pics::Rgb &knobs(int place);                                  /* the row of knobs at one of its 64 positions */
    ChoirProcessor &proc; Scene scene; Rose rose; juce::OwnedArray<Control> controls; juce::OwnedArray<Word> words; juce::OwnedArray<Stone> stones; Slot key, kind; Cup kofi; Help help { "gaensehaut" };
    juce::Image back; pics::Rgb dark, lit; double px = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override; void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0; struct Strip { int at = -1; uint32_t used = 0; pics::Rgb im; } strips[10]; uint32_t stripClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0; bool waited = true;
};
}
class ChoirEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ChoirEditor(ChoirProcessor &);
    ~ChoirEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0603)); }
    void resized() override; void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    ga_ui::Panel panel; szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override; double wanted() const;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0; ChoirProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChoirEditor)
};
