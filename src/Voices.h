/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
/* The singers, unpacked in the background, once for all windows of the plugin (juce::SharedResourcePointer). */
#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "BinaryData.h"
#include "choir.h"
class Voices : private juce::Thread
{
public:
    Voices() : juce::Thread("choir voices") { startThread(juce::Thread::Priority::normal); }
    ~Voices() override { stopThread(8000); }
    bool there() const { return tank.ready.load(std::memory_order_acquire); }
    bool wait(int ms) const { const auto end = juce::Time::getMillisecondCounter() + (juce::uint32)ms; while (!there() && juce::Time::getMillisecondCounter() < end) juce::Thread::sleep(5); return there(); }
    gh::Tank tank;
private:
    void run() override
    {
        int n = 0; const char *d = BinaryData::getNamedResource("voices_bin", n); if (d == nullptr || !tank.parse(d, (size_t)n)) return;
        std::atomic<bool> ok[2] { { false }, { false } }; std::thread other([&] { ok[1] = unpack(1); }); ok[0] = unpack(0); other.join(); if (!ok[0] || !ok[1]) return;
        if (tank.people([this] { return threadShouldExit(); })) tank.ready.store(true, std::memory_order_release);
    }
    bool unpack(int g)
    {
        int size = 0; const char *d = BinaryData::getNamedResource(g ? "women_ogg" : "men_ogg", size); if (d == nullptr) return false;
        juce::OggVorbisAudioFormat ogg; std::unique_ptr<juce::AudioFormatReader> r(ogg.createReaderFor(new juce::MemoryInputStream(d, (size_t)size, false), true)); if (r == nullptr) return false;
        const int n = (int)r->lengthInSamples; int need = 0; for (auto &s : tank.singer) if (s.wom == (g == 1)) for (auto &t : s.t) need = juce::jmax(need, t.at + t.n);
        auto &pcm = tank.pcm[g]; pcm.assign((size_t)(juce::jmax(n, need) + 4096), 0); juce::AudioBuffer<float> b((int)r->numChannels, 32768);
        for (int at = 0; at < n; at += 32768) { if (threadShouldExit()) return false; const int c = juce::jmin(32768, n - at); r->read(&b, 0, c, at, true, true); const float *s = b.getReadPointer(0); for (int k = 0; k < c; k++) pcm[(size_t)(at + k)] = (int16_t)juce::roundToInt(juce::jlimit(-1.f, 1.f, s[k]) * 32767.f); }
        return true;
    }
};
