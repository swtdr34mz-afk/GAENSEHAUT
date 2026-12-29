/* SPDX-License-Identifier: GPL-3.0-or-later
 * How long one picture takes while the sun shines and the window rises, drawn the way the system draws a window (Windows: Direct2D). */
#include "../src/PluginEditor.h"
#include <iostream>
int main()
{
    juce::ScopedJuceInitialiser_GUI gui; ChoirProcessor p; p.voices->wait(60000); p.setPlayConfigDetails(0, 2, 48000, 800); p.prepareToPlay(48000, 800); for (auto q : { gp::HOW, gp::FOLLOW }) p.param(q)->setValueNotifyingHost(0); auto now = [] { return juce::Time::getMillisecondCounterHiRes(); };
    bool bad = false; double t = now(); std::unique_ptr<juce::AudioProcessorEditor> e(p.createEditor()); std::cout << "opening: " << now() - t << " ms" << std::endl; auto &ed = dynamic_cast<ChoirEditor &>(*e);
    for (int w : { 1050, 1500, 2250, 3000 }) {

        t = now(); e->setSize(w, w * 1000 / 1500); ed.sharp(); const double fit = now() - t; juce::AudioBuffer<float> b(2, 800); juce::MidiBuffer m; m.addEvent(juce::MidiMessage::noteOn(1, 60, .95f), 0); m.addEvent(juce::MidiMessage::controllerEvent(1, 1, 127), 1); m.addEvent(juce::MidiMessage::noteOn(1, 67, .9f), 400);
        juce::Image target(juce::Image::ARGB, w, e->getHeight(), true); double sum = 0, worst = 0, moving = 0, first = 0, last = 0; int n = 0; auto bright = [&] { double a = 0; int c = 0; for (int y = 20; y < e->getHeight() / 2; y += 17) for (int x = 20; x < w; x += 17) { a += target.getPixelAt(x, y).getBrightness(); c++; } return a / c; };
        { juce::Graphics g(target); e->paintEntireComponent(g, true); } first = bright();      /* before anybody sings */
        for (int i = 0; i < 160; i++) {
            for (int k = 0; k < 3; k++) { p.processBlock(b, m); m.clear(); } p.param(gp::RISE)->setValueNotifyingHost(.6f + .4f * std::abs(std::sin((float)i * .05f)));
            const double t0 = now(); ed.panel.tick(1.0f / 60); if (i >= 60) moving += now() - t0; { juce::Graphics g(target); e->paintEntireComponent(g, true); } (void)target.getPixelAt(w / 2, 200);      /* (waits until it is really drawn) */ if (i == 159) last = bright(); if (w == 1050 && i % 12 == 0) std::cout << "light " << i << ": " << bright() << std::endl;
            const double q = now() - t0; if (i >= 60) { sum += q; worst = juce::jmax(worst, q); n++; } }
        std::cout << "window " << w << ": " << sum / n << " ms a picture (of it the movement " << moving / n << "), worst " << worst << "; new size " << fit << " ms; brightness " << first << " -> " << last << (w > 1050 || last > first * 1.25 ? "" : "  FAIL the light does not move") << std::endl; bad = bad || (w == 1050 && last <= first * 1.25);      /* only the first one starts in the dark */
        m.addEvent(juce::MidiMessage::noteOff(1, 60), 0); for (int i = 0; i < 200; i++) { p.processBlock(b, m); m.clear(); }
    }
    return bad ? 1 : 0;
}
