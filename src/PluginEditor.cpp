/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (GAENSEHAUT) */
#include "../common/SwtdPicture.h"
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace ga_ui; using namespace gp; using namespace places; using juce::Colour;

/* the layout is that of tools/design/place.py, written to Places.h by assets.py */
namespace {
const Colour AMBER(0xffff7a1c), HOT(0xfff8c270), NIGHT(0xff0a0603), FOIL(0xffd09558);      /* one light for everything that shines: amber */
constexpr int rowK[10] = { MEN, WOMEN, CROWD, MOUTH, PRESS, SWELL, LIFE, NAVE, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(952, 624, 492, 40), PREV(952, 624, 46, 40), NEXT(1400, 624, 44, 40), SAVE(1338, 624, 62, 40), NAME(1000, 624, 336, 40);
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
inline void tap(const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; }
/* cuts one light out: `weight` says where it is its own (panel units) */
template <class F> juce::Image cut(const pics::Rgb &a, const pics::Rgb &b, float s, juce::Rectangle<float> r, juce::Rectangle<float> &box, F weight)
{
    const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(juce::jmax(1, q.getWidth()), juce::jmax(1, q.getHeight())); box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
        const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue;
        const float on = sm(2, 22, (float)most) * weight(((float)(x + q.getX()) + .5f) / s, ((float)(y + q.getY()) + .5f) / s); const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); if (A8 < 1) continue;
        ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
    return im;
}
/* the light around a word: round at its ends and thinning out, never a box */
float shine(float x, float y, float hw, float hh, float soft) { const float d = std::hypot(juce::jmax(0.0f, std::abs(x) - hw), juce::jmax(0.0f, std::abs(y) - hh)), q = 1 - sm(1.5f, soft, d); return q * std::sqrt(q); }
}
void Lamp::draw(juce::Graphics &g, float l) const { if (l >= .004f && light.isValid()) exact(g, light, box.getPosition(), box.getWidth(), juce::jmin(1.0f, l)); }
bool Lamp::towards(float to, float dt, float up, float down)
{
    v += (to - v) * juce::jmin(1.0f, dt * (to > v ? up : down)); if (std::abs(v - to) < 0.004f) v = to;
    if (std::abs(v - shown) > 0.008f || (v == to && shown != to)) { shown = v; return true; } return false;
}

/* ---- what is turned */
Turned::Turned(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
void Turned::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Turned::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Turned::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Turned::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f)); touched = juce::Time::getMillisecondCounterHiRes();
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Turned::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Turned::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue(); touched = juce::Time::getMillisecondCounterHiRes();
}
void Turned::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return; touched = juce::Time::getMillisecondCounterHiRes();
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}
/* ---- the knobs: each is a picture of itself where it stands, at 64 places of its turn; between two of them it melts. The rays burn up to the value */
Control::Control(Panel &p, int i, int pr) : Turned(p, pr), index(i) {}
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < 50; }
void Control::make(float v)
{
    drawn = v; madeFor = panel.px; const auto &S = panel.dark, &B = panel.lit; const int n = juce::roundToInt(SIDE * panel.px); if (n < 4 || S.w < 4 || B.w < 4) return;
    const float at = v * 63, f = std::floor(at), q = at - f, half = SIDE * .5f, u = (float)SIDE / (float)n, s = (float)S.w / 1500, kx = KNOB_X[index], any = sm(0, .02f, v); const int i0 = juce::jlimit(0, 63, (int)f), i1 = juce::jmin(63, i0 + 1);
    std::vector<uint8_t> cap[2]; const int m = juce::jmax(2, juce::roundToInt(ROW_H * panel.px)); for (int k = 0; k < 2; k++) { if (k == 1 && q < .004f) break; const auto &r = panel.knobs(k ? i1 : i0); const float z = (float)r.h / ROW_H; const int side = r.h; const float from = kx < 750 ? kx - 50 - ROW_L : kx - 50 - ROW_R + ROW_W; const int x0 = juce::jlimit(0, r.w - side, juce::roundToInt(from * z)); cap[k].resize((size_t)(m * m * 3)); pics::scale(&r.p[(size_t)(x0 * 3)], side, side, r.w * 3, cap[k].data(), m, m, 3); }
    auto b = pics::blank(n, n);
    { const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly);
      for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half, d = std::sqrt(dx * dx + dy * dy); if (d > half) continue; float k[3], q0[3], l[3]; const float X = (kx + dx) * s - .5f, Y = (KNOB_Y - BOOK_Y + dy) * s - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
        const float on = 1 - sm(37.4f, 40.2f, d); if (on > 0) { const float px_ = (dx + 50) / ROW_H * (float)m - .5f, py = (dy + 50) / ROW_H * (float)m - .5f; const int i = juce::jlimit(0, m - 2, (int)std::floor(px_)), j = juce::jlimit(0, m - 2, (int)std::floor(py)); const float a = juce::jlimit(0.f, 1.f, px_ - (float)i), c = juce::jlimit(0.f, 1.f, py - (float)j);
            for (int z = 0; z < 3; z++) { auto get = [&](const std::vector<uint8_t> &p) { const uint8_t *e = &p[(size_t)((j * m + i) * 3 + z)]; return ((float)e[0] * (1 - a) + (float)e[3] * a) * (1 - c) + ((float)e[m * 3] * (1 - a) + (float)e[m * 3 + 3] * a) * c; }; float w = get(cap[0]); if (q >= .004f) w += (get(cap[1]) - w) * q; k[z] += (w - k[z]) * on; } }
        /* the rays: each its own light, one after the other */
        const float ang = (std::atan2(dx, -dy) * 57.29578f + 135) / 270 * 30, fl = std::floor(ang), mid = sm(.30f, .70f, ang - fl); auto burn = [&](int i) { return i < 0 || i > 30 ? 0.0f : any * juce::jlimit(0.0f, 1.0f, v * 30 - (float)i + 1); };
        float shine_ = burn((int)fl) * (1 - mid) + burn((int)fl + 1) * mid; if (ang > 30) shine_ = burn(30) * (1 - sm(.4f, 2.f, ang - 30)); else if (ang < 0) shine_ = burn(0) * (1 - sm(.4f, 2.f, -ang)); shine_ *= (1 - sm(half - 5, half - .5f, d)) * (1 - on); float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * shine_; most = juce::jmax(most, e); k[z] += e; }
        const float A = juce::jmax(on, juce::jmin(1.0f, most / 14)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); } }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || std::abs(madeFor - panel.px) > 1e-9) make(n); if (body.isValid()) exact(g, body, {}, (float)SIDE, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(84, 84), 2); }
}
/* ---- the rose window: its panes light up one after the other, from the middle to the rim */
Rose::Rose(Panel &p) : Turned(p, RISE) { setBounds(ROSE_X - HALO_S, ROSE_Y - HALO_S, 2 * HALO_S, 2 * HALO_S); }
bool Rose::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ (float)HALO_S, (float)HALO_S }) < 122; }
float Rose::level(const places::Window &w, float v)
{
    static const float LO[5] = { 0, .08f, .44f, .50f, .30f }, HI[5] = { .10f, .46f, .96f, 1.f, .6f }; const int n = w.ring == 0 ? 1 : 12; const float k = (v - LO[w.ring]) / (HI[w.ring] - LO[w.ring]) * ((float)n + 1.5f) - (float)w.at; return juce::jlimit(0.f, 1.f, k / 1.6f);
}
void Rose::fit(double px)
{
    const int n = juce::jmax(8, juce::roundToInt(2 * ROSE_S * px)); dark = pics::sized("rose0_jpg", n, n); lit = pics::sized("rose1_jpg", n, n); const auto g = pics::grey(pics::load("windows_png")); index.resize((size_t)(n * n)); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) index[(size_t)(y * n + x)] = g.p[(size_t)(((y * 2 + 1) * g.h / (2 * n)) * g.w + (x * 2 + 1) * g.w / (2 * n))];
    /* its light on what lies around: only light, no picture */
    const int m = juce::jmax(8, juce::roundToInt(2 * HALO_S * juce::jmin(1.0, px))); const auto h = pics::sized("halo_jpg", m, m); auto im = pics::blank(m, m); { const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < m; y++) for (int x = 0; x < m; x++) { const uint8_t *c = &h.p[(size_t)((y * m + x) * 3)]; const float d = std::hypot((float)x + .5f - (float)m * .5f, (float)y + .5f - (float)m * .5f) * 2 * HALO_S / (float)m, f = 1 - sm(HALO_S - 50, HALO_S - 2, d); const int a = (int)((float)juce::jmax(c[0], c[1], c[2]) * f); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)a, (uint8_t)juce::jmin(a, (int)((float)c[0] * f)), (uint8_t)juce::jmin(a, (int)((float)c[1] * f)), (uint8_t)juce::jmin(a, (int)((float)c[2] * f))); } }
    halo = pics::finished(im); shown = -1;
}
void Rose::make(float v)
{
    shown = v; const int n = dark.w; if (n < 8) return; float l[256] = {}; all = 0; for (int i = 0; i < WINDOWS; i++) { l[i] = level(WINDOW[i], v); all += l[i] * WINDOW[i].share; }
    std::vector<float> a((size_t)(n * n)), t(a.size()); const float s = (float)n / (2 * ROSE_S), c = (float)n * .5f; for (size_t i = 0; i < a.size(); i++) a[i] = l[index[i]]; const int R = juce::jmax(1, juce::roundToInt(1.6f * s)); for (int pass = 0; pass < 2; pass++) { const int step = pass ? n : 1; for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const int q = pass ? y : x; float z = 0; int k = 0; for (int e = juce::jmax(-R, -q); e <= juce::jmin(R, n - 1 - q); e++) { z += a[(size_t)(y * n + x + e * step)]; k++; } t[(size_t)(y * n + x)] = z / (float)k; } a.swap(t); }
    auto im = pics::blank(n, n); { const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { const float d = std::hypot((float)x + .5f - c, (float)y + .5f - c) / s, on = 1 - sm(ROSE_S - 6, ROSE_S - 1, d); if (on <= 0) continue; const auto i = (size_t)(y * n + x); const float in = 1 - sm(ROSE_R - 1, ROSE_R + 2, d), k = a[i] * in + all * (1 - in); const int A = juce::roundToInt(255 * on); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, A, (int)(((float)dark.p[i * 3 + (size_t)z] * (1 - k) + (float)lit.p[i * 3 + (size_t)z] * k) * on + .5f)); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)A, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); } }
    disc = pics::finished(im);
}
void Rose::step(float dt)
{
    auto &p = panel.proc; const bool held = juce::Time::getMillisecondCounterHiRes() - touched < 1400, hand = p.whole(HOW) == 0 || held;      /* (a mere click does not show the top) */ const float to = !hand ? p.risen() : p.whole(HOW) == 0 && !held ? juce::jmax(p.value(RISE), p.wheelShown.load()) : p.value(RISE); now += (to - now) * juce::jmin(1.f, dt * (hand ? 22.f : 7.f)); if (std::abs(to - now) < .0015f) now = to;
    const bool l = p.midiLearn.isLearning(p.param(RISE)->getParameterIndex()); if (std::abs(now - shown) > .003f || (now == to && shown != to)) { make(now); repaint(); } else if (l != learning) repaint(); learning = l;
}
void Rose::paint(juce::Graphics &g)
{
    if (halo.isValid() && all > .004f) { g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(juce::jmin(1.f, all)); g.drawImage(halo, getLocalBounds().toFloat()); }
    if (disc.isValid()) exact(g, disc, { (float)(HALO_S - ROSE_S), (float)(HALO_S - ROSE_S) }, 2 * ROSE_S, 1);
    if (learning) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(2 * 126, 2 * 126), 2); }
}
/* ---- the words and the two stones */
Word::Word(Panel &p, const places::Sign &w) : at(w), panel(p) { const int a = (int)std::floor(w.x0) - 15, b = (int)std::ceil(w.x1) + 15; setBounds(a, juce::roundToInt(w.y) - 26, b - a, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[w.param].name) + " " + shownAs(w.param, (float)w.value)); }
bool Word::on() const { return panel.proc.whole(at.param) == at.value; }
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) repaint(); }
void Word::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    if (isMouseOver() && !on()) { g.setColour(AMBER.withAlpha(.60f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 30, 1.5f).translated(0, 11), .7f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(at.param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(5), 6, 1.6f); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(at.param)); return; } panel.choose(at.param, at.value); }
Stone::Stone(Panel &p, const places::Sign &w) : at(w), panel(p) { const int a = juce::roundToInt(w.x0) - 26, b = juce::roundToInt(w.x1) + 6; setBounds(a, juce::roundToInt(w.y) - 26, b - a, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[w.param].name); }
bool Stone::on() const { return panel.proc.value(at.param) > .5f; }
void Stone::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 16)) repaint(); }
void Stone::paint(juce::Graphics &g)
{
    const juce::Point<float> c { at.x0 - 13 - (float)getX(), at.y - 5.6f - (float)getY() }; if (lamp.shown > .01f) { juce::ColourGradient q(AMBER.withAlpha(.42f * lamp.shown), c.x, c.y, AMBER.withAlpha(0.f), c.x + 13, c.y, true); g.setGradientFill(q); g.fillEllipse(c.x - 13, c.y - 13, 26, 26); }
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    if (isMouseOver()) { g.setColour(FOIL.withAlpha(.60f)); g.drawEllipse(c.x - 9, c.y - 9, 18, 18, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(at.param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(3), 6, 1.6f); }
}
void Stone::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(at.param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; } const bool to = !on(); swtd::gestureTouch(this, p); p->setValueNotifyingHost(to ? 1.0f : 0.0f); panel.say(juce::String(DEF[at.param].name) + "   " + (to ? "ON" : "OFF"));
}
/* ---- key and scale */
Slot::Slot(Panel &p, int pr, const float *b) : param(pr), panel(p) { setBounds((int)b[0], (int)b[2] - 18, (int)(b[1] - b[0]), 36); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
juce::String Slot::text() const
{
    const int h = panel.proc.whole(KEY) == 0 && panel.proc.whole(FOLLOW) != F_OFF ? panel.proc.heardKey() : -1; if (param == KIND && h >= 0) return shownAs(KIND, (float)(h >= 12 ? scales::MINOR : scales::MAJOR));      /* what FOLLOW sings in, not what waits */
    if (param == KIND || panel.proc.whole(KEY) > 0) return shownAs(param, panel.proc.value(param)); return h < 0 ? juce::String("AUTO") : juce::String(toneName(h)) + (h >= 12 ? "m" : "");
}
float Slot::level() const { return param == KIND ? panel.proc.whole(KEY) == 0 ? .40f : 1.f : panel.proc.whole(KEY) == 0 && text() != "AUTO" ? .62f : 1.f; }      /* without a key the scale waits; what is only heard is dimmer than what is chosen */
void Slot::step() { if (auto t = text(); t != seen || std::abs(level() - lit) > .01f) { seen = t; lit = level(); repaint(); } else if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Slot::paint(juce::Graphics &g)
{
    if (isMouseOver()) { g.setColour(AMBER.withAlpha(.10f)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(6), 5); }
    panel.hotText(g, text(), getLocalBounds().toFloat().getCentre(), param == KEY ? 16.5f : 15.5f, .065f, level(), (float)getWidth() - 16);
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(4), 6, 1.6f); }
}
void Slot::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; }
    juce::PopupMenu m; const int now = panel.proc.whole(param), n = (int)DEF[param].hi; for (int i = 0; i <= n; i++) { m.addItem(i + 1, param == KEY && i == 0 ? juce::String("Auto: every key as it is, the choir listens") : shownAs(param, (float)i), true, i == now); if (param == KEY && i == 0) m.addSeparator(); }
    juce::Component::SafePointer<Slot> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [me](int r) { if (me == nullptr || r < 1) return; if (me->param == KIND) me->panel.chooseScale(r - 1); else me->panel.choose(KEY, r - 1); });
}
void Slot::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { const int d = swtd::wheelSteps(this, w), n = (int)DEF[param].hi + 1; if (d == 0) return; const int to = ((panel.proc.whole(param) - d) % n + n) % n; if (param == KIND) panel.chooseScale(to); else panel.choose(param, to); }

/* ---- the picture */
constexpr double NATIVE = 1.0;      /* the choir is painted 1500 wide: more pixels than that it does not have */
Scene::Scene(Panel &p) : juce::Thread("gaensehaut light"), panel(p) { setInterceptsMouseClicks(false, false); setOpaque(true); setBounds(0, 0, Panel::W, SCENE_H); }
void Scene::fit(double s) { want = juce::jmin(NATIVE, s); asked = true; if (!isThreadRunning()) startThread(juce::Thread::Priority::low); notify(); }
void Scene::run()
{
    while (!threadShouldExit()) {
        if (const double p = want; p > 0 && std::abs(p - have) > 1e-6) { layers.make(p); have = p; asked = true; }
        if (ready || !asked.exchange(false) || have <= 0) { wait(-1); continue; }
        const juce::ScopedLock l(lock); buffer.resize((size_t)(layers.w * layers.h)); bw = layers.w; bh = layers.h; layers.frame(wantSun, wantTime, buffer.data()); ready = true; }
}
void Scene::show()
{
    const juce::ScopedLock l(lock); if (canvas.getWidth() != bw || canvas.getHeight() != bh) canvas = swtd::picture(juce::Image::RGB, bw, bh, false);
    { juce::Image::BitmapData b(canvas, juce::Image::BitmapData::writeOnly); for (int y = 0; y < bh; y++) { const uint32_t *s = &buffer[(size_t)(y * bw)]; if (b.pixelStride == 4) std::memcpy(b.getLinePointer(y), s, (size_t)bw * 4); else for (int x = 0; x < bw; x++) ((juce::PixelRGB *)b.getPixelPointer(x, y))->setARGB(255, (uint8_t)(s[x] >> 16), (uint8_t)(s[x] >> 8), (uint8_t)s[x]); } } ready = false; notify(); repaint();
}
void Scene::now(float s, float t) { sun = lastSun = s; time = t; wantSun = s; wantTime = t; for (int k = 0; k < 2; k++) { asked = true; notify(); for (int i = 0; i < 4000 && !ready; i++) juce::Thread::sleep(2); if (ready) show(); } }
void Scene::step(float dt)
{
    if (const int n = panel.proc.beat(); n != beatSeen) { beatSeen = n; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound: the light goes down by itself */
    if (quiet < .5f) sun = panel.proc.light(); else if (panel.proc.whole(HOW) == 1) sun = juce::jmax(0.f, sun - dt * .5f); if (ready) show(); since += dt;
    /* the rays move while somebody sings. In silence the light stays (RISE by hand), but it comes to rest and costs nothing */
    const bool sings = quiet < .5f && panel.proc.singers() > 0; flow = juce::jlimit(0.f, 1.f, flow + (sings ? dt * 1.2f : -dt * .4f)); if (sun > .002f) time += dt * flow;
    if (since > .038f && (std::abs(sun - lastSun) > .0005f || (sun > .002f && flow > 0) || lastSun < 0)) { since = 0; lastSun = sun; wantSun = sun; wantTime = time; asked = true; notify(); }      /* twenty-five pictures a second while the sun shines, none in the dark */
}
void Scene::paint(juce::Graphics &g)
{
    if (!canvas.isValid()) { g.fillAll(NIGHT); return; } g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.drawImageTransformed(canvas, std::abs((float)canvas.getWidth() - 1500 * s) < 1.0f ? juce::AffineTransform::scale(1.0f / s) : juce::AffineTransform::scale(1500.0f / (float)canvas.getWidth(), (float)SCENE_H / (float)canvas.getHeight()));
}

Panel::Panel(ChoirProcessor &p) : proc(p), scene(*this), rose(*this), key(*this, KEY, BOX[0]), kind(*this, KIND, BOX[1])
{
    setSize(W, H); setOpaque(true); { const auto m = pics::data("yeseva_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    addAndMakeVisible(scene); addAndMakeVisible(rose); for (int i = 0; i < 10; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i]) - Control::SIDE / 2, KNOB_Y - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    for (auto &w : WORD) addAndMakeVisible(words.add(new Word(*this, w))); for (auto &w : LAMP) addAndMakeVisible(stones.add(new Stone(*this, w))); addAndMakeVisible(key); addAndMakeVisible(kind);
    help.withZoom().withManual(kManual, "GAENSEHAUT"); help.setBounds(246 - 14, 644 - 14, 28, 28); addAndMakeVisible(help); kofi.setBounds(282 - 14, 644 - 14, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 7)); entry.setFont(font(17)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120a04)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, HOT); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); entry.toFront(false);
    startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; auto part = [&](float a, float b) { v.push_back({ { a - 62, 676, b - a + 124, 174 }, { a - 40, 682, b - a + 80, 26 } }); }; part(KNOB_X[0], KNOB_X[2]); part(KNOB_X[3], KNOB_X[4]); part(KNOB_X[5], KNOB_X[6]); part(KNOB_X[7], KNOB_X[9]); return v;
}
const pics::Rgb &Panel::knobs(int at)
{
    auto *q = &strips[0]; for (auto &k : strips) { if (k.at == at) { k.used = ++stripClock; return k.im; } if (k.used < q->used) q = &k; }
    q->at = at; q->used = ++stripClock; q->im = pics::unpack(pics::load("k" + juce::String(at).paddedLeft('0', 2) + "_jpg")); return q->im;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H - BOOK_Y);
    pics::each(2, [&](int i) { (i ? lit : dark) = pics::sized(i ? "lit_jpg" : "dark_jpg", w, h); }); const float z = (float)dark.w / 1500.0f; const auto off = juce::Point<float>(0, (float)-BOOK_Y);
    auto lamp = [&](Lamp &l, juce::Rectangle<float> r, auto weight) { l.light = pics::finished(cut(dark, lit, z, r + off, l.box, weight)); l.box -= off; };
    for (auto *q : words) { const float x = (q->at.x0 + q->at.x1) * .5f, y = q->at.y - 5.5f - BOOK_Y, hw = (q->at.x1 - q->at.x0) * .5f; lamp(q->lamp, q->getBounds().toFloat(), [=](float X, float Y) { return shine(X - x, Y - y, hw + 1, 6, 13); }); }
    for (auto *q : stones) { const float x = q->at.x0 - 13, y = q->at.y - 5.6f - BOOK_Y; const float wx = (q->at.x0 + q->at.x1) * .5f, hw = (q->at.x1 - q->at.x0) * .5f; lamp(q->lamp, q->getBounds().toFloat(), [=](float X, float Y) { return juce::jmax(1 - sm(4.6f, 7.4f, std::hypot(X - x, Y - y)), shine(X - wx, Y - y, hw + 1, 7, 4)); }); }
    back = pics::finished(pics::image(dark)); for (auto *k : controls) k->drawn = -1; rose.fit(s); scene.fit(s); repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .355f * h); a.draw(g);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float level, float most) const
{
    const float w0 = juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; if (w0 > most) h *= most / w0; const float w = juce::jmin(w0, most);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 18; const juce::String key = t + "/" + juce::String(h, 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((w + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setColour(juce::Colours::white); write(q, t, { (float)gw / k * .5f, (float)gh / k * .5f }, h, kern); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> o((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)o.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += o[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : o) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += o[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += o[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .60f : .85f); } }; blur(1.8f * k); blur(5.2f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)(255.0f * std::pow(juce::jmin(1.0f, sum[(size_t)(y * gw + x)] * .0042f), .62f) * .92f); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 226 / 255), (uint8_t)(v * 78 / 255), (uint8_t)(v * 5 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(c));
    g.setColour(HOT.withAlpha(level)); write(g, t, c, h, kern, w + 1);
}
void Panel::paint(juce::Graphics &g)
{
    if (!back.isValid()) { g.fillAll(NIGHT); return; }
    { juce::Graphics::ScopedSaveState k(g); g.reduceClipRegion(0, SCENE_H - 1, W, H - SCENE_H + 1); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); exact(g, back, { 0, (float)BOOK_Y }, W, 1); }
}
void Panel::paintOverChildren(juce::Graphics &g)
{
    if (!back.isValid() || !g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? shown == RISE && proc.whole(HOW) == 1 ? "RISE   NOW " + shownAs(RISE, proc.risen()) + "   UP TO " + shownAs(RISE, proc.value(RISE)) : shown == RISE && proc.wheelShown > proc.value(RISE) ? "RISE   MOD WHEEL   " + shownAs(RISE, proc.wheelShown) : juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : !proc.loaded() ? juce::String("THE CHOIR COMES IN") : soundName(), NAME.toFloat().getCentre(), 18.5f, 0.13f, entry.isVisible() ? 0.f : 1.f, (float)NAME.getWidth() - 20);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(AMBER.withAlpha(.034f)); for (float w = 1.5f; w < 12; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(HOT); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); const auto b = SAVE.toFloat().withSizeKeepingCentre(54, 20); g.setColour(HOT.withAlpha(.72f)); g.drawRoundedRectangle(b, 4, 1.1f); hotText(g, entry.isVisible() ? "OK" : "SAVE", b.getCentre(), 12.5f, 0.02f, .92f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int pr, int v)
{
    const bool hands = pr == HOW && v != proc.whole(HOW); const float rise = hands ? proc.riseFor(v) : 0;
    auto *p = proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    if (hands) { auto *r = proc.param(RISE); if (std::abs(rise - r->getValue()) > 1e-6f) { swtd::gestureTouch(this, r); r->setValueNotifyingHost(rise); } }
    say(pr == HOW ? "RISE   " + shownAs(HOW, (float)v) + (v == 1 ? "   UP TO " : "   ") + shownAs(RISE, proc.value(RISE)) : juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v), pr == HOW ? 2200 : 1300);
}
/* a scale needs a key: without one it takes the tone the left hand has heard, else the simplest */
void Panel::chooseScale(int v) { if (proc.whole(KEY) == 0) choose(KEY, 1 + (proc.heardKey() >= 0 ? proc.heardKey() % 12 : v == scales::MAJOR ? 0 : 9)); choose(KIND, v); say(juce::String(toneName(proc.whole(KEY) - 1)) + "   " + shownAs(KIND, (float)v)); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, HAND, SELF, CLEAR, DARK, LOW = 20, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    const juce::String from = shownAs(SPLIT, proc.value(SPLIT)); m.addSectionHeader("WHO GIVES THE CHORDS FOR FOLLOW"); m.addItem(HAND, "My left hand, below " + from, true, proc.whole(AUTO) == 0); m.addItem(SELF, "The choir itself, while I play the melody", true, proc.whole(AUTO) == 1);
    { juce::PopupMenu d; for (int i = 0; i < 5; i++) d.addItem(LOW + i, shownAs(SPLIT, (float)(36 + 12 * i)) + (i == 2 ? "   middle C" : ""), true, proc.whole(SPLIT) == 36 + 12 * i); m.addSubMenu("The melody begins at " + from, d, proc.whole(AUTO) == 0); }
    m.addSectionHeader("SOUND"); m.addItem(CLEAR, "Clear", true, proc.whole(COLOUR) == 0); m.addItem(DARK, "Dark, to stand behind an organ", true, proc.whole(COLOUR) == 1);
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == HAND || r == SELF) me->choose(AUTO, r == SELF ? 1 : 0);
        else if (r == CLEAR || r == DARK) me->choose(COLOUR, r == DARK ? 1 : 0);
        else if (r >= LOW && r < LOW + 5) me->choose(SPLIT, 36 + 12 * (r - LOW));
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are stamped like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); }
    auto *p = dynamic_cast<Panel *>(getParentComponent()); g.setColour(FOIL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (p) p->write(g, "?", c.getCentre(), 16.5f, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(FOIL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    scene.step(dt); rose.step(dt); key.step(); kind.step(); for (auto *w : words) w->step(dt); for (auto *b : stones) b->step(dt); if (waited && proc.loaded()) { waited = false; repaint(DISPLAY); } if (shown == RISE) { const int r = juce::roundToInt(100 * proc.risen()); if (rose.open || r != risenSeen) { risenSeen = r; repaint(DISPLAY); } }
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

ChoirEditor::ChoirEditor(ChoirProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, HOT, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "gaensehaut", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<ga_ui::Turned *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<ga_ui::Stone *>(&c)) f.label = DEF[b->at.param].name;
        else if (auto *w = dynamic_cast<ga_ui::Word *>(&c)) f.label = DEF[w->at.param].name;
        else if (auto *q = dynamic_cast<ga_ui::Slot *>(&c)) f.label = DEF[q->param].name;
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("GAENSEHAUT", false);
    if (welcome::pending("GAENSEHAUT")) {
        welcome::Card::Info i; i.plugin = "GAENSEHAUT"; i.title = juce::String::fromUTF8("G\xc3\x84NSEHAUT"); i.signature = { "LAST AMEN", "BEFORE DAWN", "CRYPT MONKS" }; i.glow = AMBER;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<ChoirEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
ChoirEditor::~ChoirEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double ChoirEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void ChoirEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void ChoirEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
