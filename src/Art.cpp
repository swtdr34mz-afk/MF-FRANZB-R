/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
#include "Art.h"
#include <cmath>
#include <map>
#include <vector>

using juce::Colour;
using juce::Image;

namespace {
constexpr float PI = 3.14159265f;

struct Rng {
    juce::uint32 s;
    explicit Rng(juce::uint32 seed) : s(seed * 2654435761u + 0x9E3779B9u) { if (!s) s = 1; next(); next(); }
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) / 16777216.0f; }   /* 0..1 */
    float bi() { return next() * 2.0f - 1.0f; }
};
inline juce::uint8 c8(float v) { return (juce::uint8)juce::jlimit(0, 255, (int)std::lround(v)); }
inline float smooth(float t) { t = juce::jlimit(0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }

/* value noise: a grid of random values, smoothly interpolated */
struct Noise2 {
    int gw, gh; float cell; std::vector<float> v;
    Noise2(int w, int h, float c, juce::uint32 seed) : gw((int)(w / c) + 3), gh((int)(h / c) + 3), cell(c), v((size_t)(gw * gh))
    { Rng r(seed); for (auto &x : v) x = r.bi(); }
    float at(float x, float y) const
    {
        float fx = x / cell, fy = y / cell;
        int ix = (int)fx, iy = (int)fy;
        float tx = smooth(fx - (float)ix), ty = smooth(fy - (float)iy);
        auto g = [&](int a, int b) { return v[(size_t)(juce::jlimit(0, gh - 1, b) * gw + juce::jlimit(0, gw - 1, a))]; };
        float a = g(ix, iy) + (g(ix + 1, iy) - g(ix, iy)) * tx;
        float b = g(ix, iy + 1) + (g(ix + 1, iy + 1) - g(ix, iy + 1)) * tx;
        return a + (b - a) * ty;
    }
};

juce::Point<float> gLamp{ 560.0f, -900.0f };
float gReach = 1800.0f;
} // namespace

namespace fb_art {

void setLamp(juce::Point<float> lamp, float reach) { gLamp = lamp; gReach = reach; }

float lampAt(juce::Point<float> p)
{
    /* the reflection of a lamp in a curved gloss: strong under it, fading with the distance, and broken up (a dome
       facing a little away, a hand's shadow): here and there, not everywhere */
    float d = p.getDistanceFrom({ gLamp.x, 0.0f }) / gReach;
    float base = std::exp(-d * d * 2.2f);
    float patch = 0.65f + 0.35f * std::sin(p.x * 0.011f + 1.3f) * std::cos(p.y * 0.017f - 0.4f);
    return juce::jlimit(0.0f, 1.0f, base * patch);
}
juce::Point<float> lampDir(juce::Point<float> p)
{
    auto d = gLamp - p;
    float l = std::sqrt(d.x * d.x + d.y * d.y);
    return l > 0 ? d / l : juce::Point<float>(0, -1);
}

/* ------------------------------------------------------------------------------------- wood --- */
Image woodCheek(int w, int h, bool right, juce::Point<float> origin)
{
    Image img(Image::ARGB, (int)(w * SCALE), (int)(h * SCALE), true);
    const int W = img.getWidth(), H = img.getHeight();
    {
        Image::BitmapData bd(img, Image::BitmapData::writeOnly);
        Rng rng(right ? 0x0A11u : 0x0A12u);
        Noise2 wob((int)W, (int)H, 160.0f, right ? 7u : 9u), band((int)W, (int)H, 40.0f, right ? 21u : 23u), fine((int)W, (int)H, 3.0f, right ? 11u : 13u);
        std::vector<float> pore((size_t)(W * H), 0.0f);
        for (int i = 0, n = W * H / 300; i < n; i++) {           /* oak's pores: short dark dashes along the grain */
            int x = (int)(rng.next() * (float)W), y = (int)(rng.next() * (float)H), len = 3 + (int)(rng.next() * 14.0f);
            float a = 0.2f + 0.45f * rng.next();
            for (int k = 0; k < len && y + k < H; k++) pore[(size_t)((y + k) * W + x)] = a;
        }
        const float rr = 16.0f * SCALE;                           /* the rounded corners */
        for (int y = 0; y < H; y++) {
            for (int x = 0; x < W; x++) {
                float fx = (float)x / (float)W;
                float t = right ? 1.0f - fx : fx;                  /* 0 the outside, 1 against the panel */
                /* the corners: transparent outside the rounding */
                float cx = juce::jlimit(rr, (float)W - rr, (float)x), cy = juce::jlimit(rr, (float)H - rr, (float)y);
                float dc = std::hypot((float)x - cx, (float)y - cy);
                if (dc > rr) { bd.setPixelColour(x, y, Colour(0x00000000)); continue; }
                float alpha = juce::jlimit(0.0f, 1.0f, rr - dc + 0.5f);
                /* the grain: straight, fine lines down the board, drifting a little; wider bands of early and late wood */
                float drift = 7.0f * wob.at((float)x, (float)y) + 2.0f * std::sin((float)y * 0.0021f + fx * 2.0f);
                float u = (float)x + drift;
                float lines = 0.5f + 0.5f * std::sin(u * 0.62f + 1.3f * std::sin(u * 0.045f));
                lines = std::pow(lines, 5.0f);
                float bands = 0.5f + 0.5f * std::sin(u * 0.085f + 2.0f * band.at((float)x * 0.5f, (float)y * 0.08f));
                float flake = 0.05f * fine.at((float)x, (float)y * 0.2f);
                /* the edges are rounded: the outside face lit, the inner edge falling into shadow */
                float shade = 0.80f + 0.20f * std::sin(juce::jlimit(0.0f, 1.0f, t * 1.15f) * PI);
                if (t > 0.92f) shade *= 0.62f + 0.38f * (1.0f - (t - 0.92f) / 0.08f);
                if (t < 0.05f) shade *= 0.8f + 0.2f * t / 0.05f;
                float ly = 1.04f - 0.2f * (float)y / (float)H;        /* the lamp above */
                float p = pore[(size_t)(y * W + x)];
                float dark = 0.32f * lines + 0.16f * bands + 0.35f * p;
                float r = (204.0f - 120.0f * dark + 70.0f * flake) * shade * ly;
                float g = (132.0f - 88.0f * dark + 45.0f * flake) * shade * ly;
                float b = (62.0f - 44.0f * dark + 20.0f * flake) * shade * ly;
                /* the varnish: the lamp's reflection, a soft band only where the cheek faces it */
                juce::Point<float> pp(origin.x + (float)x / SCALE, origin.y + (float)y / SCALE);
                float gl = lampAt(pp) * std::exp(-std::pow((t - 0.35f) / 0.22f, 2.0f)) * (0.55f + 0.45f * std::sin((float)y * 0.004f + (right ? 2.0f : 0.0f)));
                r += 70.0f * gl; g += 58.0f * gl; b += 40.0f * gl;
                bd.setPixelColour(x, y, Colour(c8(r), c8(g), c8(b)).withAlpha(alpha));
            }
        }
    }
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    Rng r(right ? 0xD1u : 0xD2u);
    for (int i = 0; i < 5; i++) {                                 /* dents and a scuff or two from being moved around */
        float x = (float)w * (0.2f + 0.6f * r.next()), y = (float)h * r.next(), s = 1.0f + r.next() * 2.0f;
        g.setColour(Colour(0x30180c04)); g.fillEllipse(x - s, y - s * 0.6f, 2 * s, 1.2f * s);
        g.setColour(Colour(0x14ffffff)); g.fillEllipse(x - s * 0.6f, y - s * 0.9f, s, s * 0.5f);
    }
    for (int i = 0; i < 3; i++) {
        float x = (float)w * (0.15f + 0.7f * r.next()), y = (float)h * r.next(), len = 8.0f + r.next() * 20.0f;
        g.setColour(Colour(0x1effe8c8)); g.drawLine(x, y, x + r.bi() * 4.0f, y + len, 0.45f);
    }
    /* the top and bottom end grain, a touch darker */
    juce::ColourGradient top(Colour(0x50000000), 0, 0, Colour(0x00000000), 0, 18, false);
    g.setGradientFill(top); g.fillRect(0, 0, w, 18);
    juce::ColourGradient bot(Colour(0x00000000), 0, (float)h - 22, Colour(0x70000000), 0, (float)h, false);
    g.setGradientFill(bot); g.fillRect(0.0f, (float)h - 22, (float)w, 22.0f);
    return img;
}

/* ------------------------------------------------------------------------------------- face --- */
Image face(int w, int h, juce::uint32 seed)
{
    Image img(Image::RGB, (int)(w * SCALE), (int)(h * SCALE), false);
    const int W = img.getWidth(), H = img.getHeight();
    Image::BitmapData bd(img, Image::BitmapData::writeOnly);
    Noise2 peel(W, H, 7.0f, seed), peel2(W, H, 2.2f, seed + 1), cloud(W, H, 240.0f, seed + 2);
    Rng rng(seed + 3);
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float fx = (float)x / (float)W, fy = (float)y / (float)H;
            float v = 21.0f - 7.0f * fy;                                     /* the light from above */
            v += 2.2f * peel.at((float)x, (float)y) + 1.2f * peel2.at((float)x, (float)y) + rng.bi() * 0.9f;   /* the powder coat */
            v += 1.6f * cloud.at((float)x, (float)y);                        /* (never perfectly even) */
            float dx = (fx - 0.27f) / 0.45f, dy = (fy + 0.1f) / 0.55f;
            v += 6.0f * std::exp(-(dx * dx + dy * dy));                      /* the lamp's soft spill on the matt black */
            float ex = std::min(fx, 1.0f - fx) * 30.0f, ey = std::min(fy, 1.0f - fy) * 22.0f;
            v *= 0.86f + 0.14f * std::min(1.0f, std::min(ex, ey));
            bd.setPixelColour(x, y, Colour(c8(v), c8(v + 0.3f), c8(v + 1.1f)));
        }
    return img;
}

void rearStrip(juce::Graphics &g, juce::Rectangle<float> r)
{
    /* the case's top behind the face: dark, seen from a little above, lit from the front */
    juce::ColourGradient cg(Colour(0xff050506), 0, r.getY(), Colour(0xff1d1e21), 0, r.getBottom() - 6, false);
    g.setGradientFill(cg); g.fillRect(r);
    g.setColour(Colour(0xff2c2d31)); g.drawLine(r.getX(), r.getBottom() - 6.5f, r.getRight(), r.getBottom() - 6.5f, 1.0f);
    juce::ColourGradient lip(Colour(0xff26272a), 0, r.getBottom() - 6, Colour(0xff0b0b0c), 0, r.getBottom(), false);
    g.setGradientFill(lip); g.fillRect(r.withTop(r.getBottom() - 6));
}

static void knurl(juce::Graphics &g, juce::Rectangle<float> b, int n, float bright)
{
    for (int i = 0; i < n; i++) {
        float t = ((float)i + 0.5f) / (float)n;
        float l = std::pow(std::sin(t * PI), 0.7f);
        float v = 18.0f + 60.0f * l * bright * (0.7f + 0.3f * std::sin(t * 9.0f));
        g.setColour(Colour(c8(v), c8(v), c8(v + 2)));
        float x = b.getX() + b.getWidth() * t;
        g.drawLine(x, b.getY(), x, b.getBottom(), b.getWidth() / (float)n * 0.55f);
    }
}

void rearJack(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 v)
{
    /* a 6.3 mm socket on the back: its nut and its threaded sleeve stand over the case's edge */
    Rng rn(v);
    juce::Rectangle<float> nut(c.x - r, c.y - r * 0.55f, 2 * r, r * 1.3f);
    g.setColour(Colour(0x90000000)); g.fillRoundedRectangle(nut.translated(0, 2.5f).expanded(1.5f), 3.0f);
    juce::ColourGradient body(Colour(0xff2a2b2e), nut.getX(), 0, Colour(0xff0c0c0d), nut.getRight(), 0, false);
    body.addColour(0.3, Colour(0xff3c3d41));
    g.setGradientFill(body); g.fillRoundedRectangle(nut, 2.5f);
    knurl(g, nut.reduced(2.0f, 3.0f), 16, 0.8f + 0.3f * rn.next());
    juce::Rectangle<float> top(c.x - r * 0.98f, nut.getY() - r * 0.24f, r * 1.96f, r * 0.5f);
    juce::ColourGradient tg(Colour(0xff4a4b50), top.getX(), top.getY(), Colour(0xff151517), top.getRight(), top.getBottom(), false);
    g.setGradientFill(tg); g.fillEllipse(top);
    g.setColour(Colour(0xff050505)); g.fillEllipse(top.reduced(r * 0.42f, r * 0.11f));
    g.setColour(Colour(0x40ffffff)); g.drawEllipse(top.reduced(0.6f), 0.7f);
}
void rearSwitch(juce::Graphics &g, juce::Point<float> c)
{
    juce::Rectangle<float> b(c.x - 15, c.y - 13, 30, 26);
    g.setColour(Colour(0xa0000000)); g.fillRoundedRectangle(b.translated(0, 3).expanded(2), 4);
    g.setColour(Colour(0xff111112)); g.fillRoundedRectangle(b.expanded(2.5f), 4);
    juce::ColourGradient rg(Colour(0xffff4a3a), b.getX(), b.getY(), Colour(0xff8a0f0a), b.getX(), b.getBottom(), false);
    rg.addColour(0.45, Colour(0xffd8251a));
    g.setGradientFill(rg); g.fillRoundedRectangle(b, 3);
    g.setColour(Colour(0x60ffffff)); g.drawLine(b.getX() + 3, b.getY() + 2, b.getRight() - 3, b.getY() + 2, 1.2f);
    g.setColour(Colour(0x50000000)); g.drawLine(b.getX() + 2, b.getCentreY() + 2, b.getRight() - 2, b.getCentreY() + 2, 1.0f);
}
void rearMidi(juce::Graphics &g, juce::Point<float> c, float r)
{
    juce::Rectangle<float> b(c.x - r, c.y - r * 0.5f, 2 * r, r * 1.1f);
    g.setColour(Colour(0x80000000)); g.fillRoundedRectangle(b.translated(0, 2).expanded(1), 3);
    juce::ColourGradient mg(Colour(0xff6c6e72), b.getX(), 0, Colour(0xff2a2b2e), b.getRight(), 0, false);
    mg.addColour(0.35, Colour(0xff9a9ca0));
    g.setGradientFill(mg); g.fillRoundedRectangle(b, 2.5f);
    g.setColour(Colour(0xff0b0b0c)); g.fillRoundedRectangle(b.reduced(r * 0.22f, r * 0.18f), 2.0f);
}

/* ------------------------------------------------------------------------------------ grime --- */
void grime(juce::Graphics &g, juce::Rectangle<float> a, const std::vector<juce::Point<float>> &hot, juce::uint32 seed)
{
    Rng r(seed);
    juce::Graphics::ScopedSaveState ss(g);
    g.reduceClipRegion(a.toNearestInt());
    /* smudges where the fingers go: a greasy sheen, never round, a print's ridges here and there */
    for (auto &h : hot) {
        if (r.next() < 0.45f) continue;
        float x = h.x + r.bi() * 14.0f, y = h.y + r.bi() * 10.0f, len = 18.0f + r.next() * 26.0f, rot = r.bi() * 1.2f;
        juce::Graphics::ScopedSaveState s2(g);
        g.addTransform(juce::AffineTransform::rotation(rot, x, y));
        for (int b = 0, nb = 3 + (int)(r.next() * 4.0f); b < nb; b++) {
            float bx = x + r.bi() * len * 0.4f, by = y + r.bi() * len * 0.12f;
            float rx = 5.0f + r.next() * len * 0.3f, ry = rx * (0.35f + 0.35f * r.next());
            juce::ColourGradient sm(Colour(0x08ffffff), bx, by, Colour(0x00ffffff), bx + rx, by, true);
            g.setGradientFill(sm); g.fillEllipse(bx - rx, by - ry, 2 * rx, 2 * ry);
        }
        if (r.next() < 0.6f) {
            float fw = 6.0f + r.next() * 4.0f;
            g.setColour(Colour(0x0affffff));
            for (float q = 1.0f; q < fw; q += 0.75f) {
                juce::Path ridge;
                ridge.addCentredArc(x, y, q, q * 1.35f, 0.0f, -2.5f + r.bi() * 0.3f, 2.5f + r.bi() * 0.3f, true);
                g.strokePath(ridge, juce::PathStrokeType(0.26f));
            }
        }
    }
    /* a cloth's wipe across the middle */
    for (int k = 0; k < 2; k++) {
        float cx = a.getX() + a.getWidth() * (0.3f + 0.4f * r.next()), cy = a.getY() + a.getHeight() * (0.5f + 0.3f * r.next());
        for (int i = 0; i < 8; i++) {
            juce::Path arc;
            float rr = 120.0f + 6.0f * (float)i + r.next() * 4.0f;
            arc.addCentredArc(cx, cy + rr, rr * 1.6f, rr, 0.0f, -0.35f, 0.3f, true);
            g.setColour(Colour(0xffffffff).withAlpha(0.008f + 0.008f * r.next()));
            g.strokePath(arc, juce::PathStrokeType(0.6f + r.next()));
        }
    }
    /* fine scratches, mostly short */
    for (int i = 0, n = 34 + (int)(r.next() * 12.0f); i < n; i++) {
        float x = a.getX() + r.next() * a.getWidth(), y = a.getY() + r.next() * a.getHeight();
        float len = 4.0f + r.next() * r.next() * 50.0f, an = r.bi() * 0.7f + (r.next() < 0.5f ? 0.0f : 1.57f);
        float x2 = x + std::cos(an) * len, y2 = y + std::sin(an) * len;
        g.setColour(Colour(0xffffffff).withAlpha(0.03f + 0.06f * r.next()));
        g.drawLine(x, y, x2, y2, 0.3f);
    }
    /* one deeper scratch in the bottom left corner, a nick at the top right */
    {
        float x = a.getX() + 60.0f, y = a.getBottom() - 70.0f;
        g.setColour(Colour(0x2affffff)); g.drawLine(x, y, x + 34.0f, y + 9.0f, 0.55f);
        g.setColour(Colour(0x40000000)); g.drawLine(x, y + 0.6f, x + 34.0f, y + 9.6f, 0.4f);
        g.setColour(Colour(0x22ffffff)); g.fillEllipse(a.getRight() - 40.0f, a.getY() + 30.0f, 2.2f, 1.4f);
    }
    /* dust: specks, more toward the bottom and the corners, a few lint fibres */
    int n = (int)(a.getWidth() * a.getHeight() / 650.0f);
    for (int i = 0; i < n; i++) {
        float x = a.getX() + r.next() * a.getWidth(), y = a.getY() + r.next() * a.getHeight();
        float ex = std::min(x - a.getX(), a.getRight() - x) / (a.getWidth() * 0.5f), ey = (y - a.getY()) / a.getHeight();
        if (r.next() > 0.3f + 0.45f * ey + 0.35f * (1.0f - ex)) continue;
        float sz = 0.16f + r.next() * r.next() * 0.85f;
        g.setColour(Colour(0xffd9d5cb).withAlpha(0.08f + 0.28f * r.next()));
        g.fillEllipse(x - sz, y - sz, 2 * sz, 2 * sz);
    }
    for (int i = 0, m = (int)(a.getWidth() * a.getHeight() / 70000.0f); i < m; i++) {
        float x = a.getX() + r.next() * a.getWidth(), y = a.getY() + a.getHeight() * (0.3f + 0.7f * r.next());
        float len = 3.0f + r.next() * 8.0f, an = r.next() * 6.28f;
        juce::Path p;
        p.startNewSubPath(x, y);
        p.quadraticTo(x + std::cos(an) * len * 0.5f + r.bi() * 3.0f, y + std::sin(an) * len * 0.5f + r.bi() * 3.0f, x + std::cos(an) * len, y + std::sin(an) * len);
        g.setColour(Colour(0xffd8d4ca).withAlpha(0.10f + 0.12f * r.next()));
        g.strokePath(p, juce::PathStrokeType(0.3f));
    }
}

/* ----------------------------------------------------------------------------------- knobs --- */
static std::map<juce::int64, KnobImages> *knobCache = nullptr;
static std::map<juce::int64, Image> *capCache = nullptr;
void releaseCaches()
{
    delete knobCache; knobCache = nullptr;
    delete capCache; capCache = nullptr;
}

KnobImages knob(float d, juce::Point<float> at, juce::uint32 variant)
{
    if (knobCache == nullptr) knobCache = new std::map<juce::int64, KnobImages>();
    juce::int64 key = ((juce::int64)std::lround(d * 10.0f) << 40) ^ ((juce::int64)std::lround(at.x) << 20) ^ (juce::int64)std::lround(at.y) ^ ((juce::int64)variant << 52);
    if (auto it = knobCache->find(key); it != knobCache->end()) return it->second;
    Rng rv(variant);
    /* each knob its own: the black a hair warmer or greyer (one of them replaced once), its gloss, a worn edge,
       dust in the ribs, a scuff */
    const float tint = rv.bi(), wear = rv.next(), replaced = rv.next() < 0.07f ? 1.0f : 0.0f;
    const float lamp = lampAt(at);
    const auto ld = lampDir(at);
    float size = d + 30.0f;
    KnobImages out;
    out.body = Image(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    out.gloss = Image(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    const float cx = size * 0.5f, cy = size * 0.5f, R = d * 0.5f;
    {
        juce::Graphics g(out.body);
        g.addTransform(juce::AffineTransform::scale(SCALE));
        juce::Path disc; disc.addEllipse(cx - R, cy - R, d, d);
        /* the shadow, away from the lamp */
        juce::DropShadow(Colour(0xc0000000), (int)(R * 0.5f), { (int)std::lround(-ld.x * 3.0f), (int)std::lround(4.0f - ld.y) }).drawForPath(g, disc);
        juce::DropShadow(Colour(0xa0000000), 2, { 0, 2 }).drawForPath(g, disc);
        /* the body: black plastic, its side ribbed; each rib catches the light by its angle */
        auto base = Colour(c8(14 + 2 * tint + 9 * replaced), c8(14 + tint + 7 * replaced), c8(16 + 4 * replaced));
        g.setColour(base); g.fillPath(disc);
        const int N = (int)(d * 1.25f);
        const float la = std::atan2(ld.x, -ld.y);
        for (int i = 0; i < N; i++) {
            float a = 2.0f * PI * ((float)i + 0.5f) / (float)N;
            float L = 0.5f + 0.5f * std::cos(a - la);
            float b = 10.0f + (30.0f + 40.0f * lamp) * L * L * L * (0.8f + 0.4f * wear);
            if (rv.next() < 0.04f) b += 22.0f;                          /* (a rib polished by thumbs) */
            g.setColour(Colour(c8(b + tint * 2), c8(b + tint), c8(b + 2)));
            float r0 = R * 0.83f, r1 = R - 0.5f;
            g.drawLine(cx + std::sin(a) * r0, cy - std::cos(a) * r0, cx + std::sin(a) * r1, cy - std::cos(a) * r1, 0.9f);
        }
        /* the top: satin, a slow dome */
        float rt = R * 0.82f;
        juce::Rectangle<float> top(cx - rt, cy - rt, 2 * rt, 2 * rt);
        g.setColour(Colour(0xff030303)); g.drawEllipse(top.expanded(0.6f), 1.2f);
        juce::ColourGradient tg(base.brighter(0.5f + 0.4f * lamp), cx + ld.x * rt * 0.6f, cy + ld.y * rt * 0.6f, base.darker(0.4f), cx - ld.x * rt, cy - ld.y * rt, true);
        g.setGradientFill(tg); g.fillEllipse(top);
        Rng tex(variant * 31u + 7u);
        for (float rr = rt; rr > 1.0f; rr -= 0.5f) {                     /* (the mould's fine rings) */
            float v = tex.bi();
            g.setColour(v > 0 ? Colour(0xffffffff).withAlpha(0.012f * v) : Colour(0xff000000).withAlpha(-0.03f * v));
            g.drawEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr, 0.35f);
        }
        /* use: scuffs, dust in the ribs and on the top */
        juce::Graphics::ScopedSaveState s2(g);
        for (int i = 0, n = 1 + (int)(rv.next() * 4.0f); i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = rt * (0.3f + 0.6f * rv.next()), len = 0.2f + rv.next() * 0.6f;
            juce::Path arc; arc.addCentredArc(cx, cy, rr, rr, 0.0f, a, a + len, true);
            g.setColour(Colour(0xffffffff).withAlpha(0.035f + 0.05f * rv.next()));
            g.strokePath(arc, juce::PathStrokeType(0.3f));
        }
        for (int i = 0, n = 2 + (int)(rv.next() * 7.0f); i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = R * (0.83f + 0.15f * rv.next()), sz = 0.18f + rv.next() * 0.3f;
            g.setColour(Colour(0xffcfcac0).withAlpha(0.25f + 0.35f * rv.next()));
            g.fillEllipse(cx + std::sin(a) * rr - sz, cy - std::cos(a) * rr - sz, 2 * sz, 2 * sz);
        }
        for (int i = 0, n = (int)(rv.next() * 3.0f); i < n; i++) {
            float a = rv.next() * 2.0f * PI, rr = rt * rv.next() * 0.9f, sz = 0.15f + rv.next() * 0.2f;
            g.setColour(Colour(0xffbdb8ad).withAlpha(0.18f + 0.2f * rv.next()));
            g.fillEllipse(cx + std::sin(a) * rr - sz, cy - std::cos(a) * rr - sz, 2 * sz, 2 * sz);
        }
    }
    {
        /* the gloss: the lamp's reflection on the dome and along the edge toward it; strong only near the lamp */
        juce::Graphics g(out.gloss);
        g.addTransform(juce::AffineTransform::scale(SCALE));
        float rt = R * 0.82f, k = lamp * (0.75f + 0.5f * wear);
        float hx = cx + ld.x * rt * 0.46f, hy = cy + ld.y * rt * 0.46f;
        if (k > 0.02f) {
            juce::ColourGradient hl(Colour(0xffffffff).withAlpha(0.30f * k), hx, hy, Colour(0x00ffffff), hx + rt * 0.55f, hy, true);
            g.setGradientFill(hl); g.fillEllipse(hx - rt * 0.55f, hy - rt * 0.4f, rt * 1.1f, rt * 0.8f);
            g.setColour(Colour(0xffffffff).withAlpha(0.22f * k));
            g.fillEllipse(hx - rt * 0.12f, hy - rt * 0.08f, rt * 0.24f, rt * 0.16f);
        }
        juce::Path rim;
        float la = std::atan2(ld.x, -ld.y);
        rim.addCentredArc(cx, cy, rt - 0.4f, rt - 0.4f, 0.0f, la - 0.9f, la + 0.9f, true);
        g.setColour(Colour(0xffffffff).withAlpha(0.06f + 0.16f * lamp));
        g.strokePath(rim, juce::PathStrokeType(0.8f));
    }
    (*knobCache)[key] = out;
    return out;
}

Image buttonCap(float d, juce::Point<float> at, juce::uint32 variant)
{
    if (capCache == nullptr) capCache = new std::map<juce::int64, Image>();
    juce::int64 key = ((juce::int64)std::lround(d * 10.0f) << 40) ^ ((juce::int64)std::lround(at.x) << 20) ^ (juce::int64)std::lround(at.y) ^ ((juce::int64)variant << 52);
    if (auto it = capCache->find(key); it != capCache->end()) return it->second;
    Rng rv(variant);
    const float lamp = lampAt(at);
    const auto ld = lampDir(at);
    float size = d + 18.0f;
    Image img(Image::ARGB, (int)(size * SCALE), (int)(size * SCALE), true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    float cx = size * 0.5f, cy = size * 0.5f, R = d * 0.5f;
    /* the hole in the face, a dark collar, the cap standing in it */
    g.setColour(Colour(0xff020202)); g.fillEllipse(cx - R - 2.4f, cy - R - 2.4f, 2 * R + 4.8f, 2 * R + 4.8f);
    g.setColour(Colour(0x22ffffff)); g.drawEllipse(cx - R - 2.6f, cy - R - 2.2f, 2 * R + 5.2f, 2 * R + 5.2f, 0.6f);
    juce::Path cap; cap.addEllipse(cx - R, cy - R, 2 * R, 2 * R);
    juce::DropShadow(Colour(0xb0000000), 3, { 0, 2 }).drawForPath(g, cap);
    float var = rv.bi();
    juce::ColourGradient body(Colour(0xff2c2c2e).withMultipliedBrightness(1.0f + 0.15f * var + 0.5f * lamp), cx + ld.x * R * 0.5f, cy + ld.y * R * 0.5f,
                              Colour(0xff080809), cx - ld.x * R, cy - ld.y * R, true);
    g.setGradientFill(body); g.fillPath(cap);
    g.setColour(Colour(0xff000000)); g.drawEllipse(cx - R, cy - R, 2 * R, 2 * R, 0.6f);
    float k = lamp * (0.6f + 0.4f * rv.next());
    if (k > 0.03f) {
        float hx = cx + ld.x * R * 0.45f, hy = cy + ld.y * R * 0.45f;
        juce::ColourGradient hl(Colour(0xffffffff).withAlpha(0.4f * k), hx, hy, Colour(0x00ffffff), hx + R * 0.5f, hy, true);
        g.setGradientFill(hl); g.fillEllipse(hx - R * 0.5f, hy - R * 0.35f, R, R * 0.7f);
    }
    if (rv.next() < 0.5f) {                                       /* a thumb's shine, dust at the collar */
        g.setColour(Colour(0x0cffffff)); g.fillEllipse(cx - R * 0.4f, cy - R * 0.3f, R * 0.8f, R * 0.6f);
    }
    for (int i = 0, n = (int)(rv.next() * 4.0f); i < n; i++) {
        float a = rv.next() * 6.28f, rr = R + 1.0f + rv.next() * 1.2f, sz = 0.2f + rv.next() * 0.25f;
        g.setColour(Colour(0xffd0cbc0).withAlpha(0.3f + 0.3f * rv.next()));
        g.fillEllipse(cx + std::sin(a) * rr - sz, cy - std::cos(a) * rr - sz, 2 * sz, 2 * sz);
    }
    (*capCache)[key] = img;
    return img;
}

void jack(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 v)
{
    Rng rv(v);
    const float lamp = lampAt(c);
    /* the nut: nickel, a little dulled; the socket's black throat */
    g.setColour(Colour(0x90000000)); g.fillEllipse(c.x - r - 1.0f, c.y - r + 1.2f, 2 * r + 2.0f, 2 * r + 2.0f);
    juce::ColourGradient ng(Colour(0xffb4b6b8).withMultipliedBrightness(0.9f + 0.3f * lamp), c.x - r * 0.6f, c.y - r * 0.7f,
                            Colour(0xff3c3e41), c.x + r * 0.7f, c.y + r * 0.8f, false);
    ng.addColour(0.55, Colour(0xff7c7f83));
    g.setGradientFill(ng); g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
    for (float rr = r - 0.5f; rr > r * 0.5f; rr -= 0.55f) {           /* (turned rings) */
        g.setColour((rv.next() < 0.5f ? Colour(0xffffffff) : Colour(0xff000000)).withAlpha(0.06f));
        g.drawEllipse(c.x - rr, c.y - rr, 2 * rr, 2 * rr, 0.3f);
    }
    float ri = r * 0.52f;
    g.setColour(Colour(0xff1a1b1d)); g.fillEllipse(c.x - ri - 0.8f, c.y - ri - 0.8f, 2 * ri + 1.6f, 2 * ri + 1.6f);
    juce::ColourGradient hg(Colour(0xff000000), c.x, c.y - ri * 0.3f, Colour(0xff141416), c.x, c.y + ri, true);
    g.setGradientFill(hg); g.fillEllipse(c.x - ri, c.y - ri, 2 * ri, 2 * ri);
    g.setColour(Colour(0x30ffffff)); g.drawEllipse(c.x - ri, c.y - ri + 0.5f, 2 * ri, 2 * ri, 0.5f);
    g.setColour(Colour(0xffffffff).withAlpha(0.25f * lamp));
    g.fillEllipse(c.x - r * 0.55f, c.y - r * 0.85f, r * 0.7f, r * 0.3f);
}

Image faderCap(juce::Point<float> at, juce::uint32 variant)
{
    Rng rv(variant);
    const float lamp = lampAt(at);
    Image im(Image::ARGB, (int)(40 * SCALE), (int)(30 * SCALE), true);
    juce::Graphics g(im);
    g.addTransform(juce::AffineTransform::scale(SCALE));
    juce::Rectangle<float> c(5, 5, 30, 18);
    juce::Path p; p.addRoundedRectangle(c, 2.5f);
    juce::DropShadow(Colour(0xc0000000), 5, { 0, 4 }).drawForPath(g, p);
    juce::ColourGradient body(Colour(0xff3a3b3f).withMultipliedBrightness(1.0f + 0.4f * lamp), 0, c.getY(), Colour(0xff0e0e10), 0, c.getBottom(), false);
    body.addColour(0.5, Colour(0xff1e1f22));
    g.setGradientFill(body); g.fillPath(p);
    g.setColour(Colour(0x60ffffff).withMultipliedAlpha(0.6f + 0.4f * lamp)); g.drawLine(c.getX() + 2, c.getY() + 0.7f, c.getRight() - 2, c.getY() + 0.7f, 0.8f);
    for (int i = 1; i < 6; i++) {                                 /* the grip ridges */
        float y = c.getY() + 2.5f * (float)i;
        if (std::abs(y - c.getCentreY()) < 2.0f) continue;
        g.setColour(Colour(0x30000000)); g.drawLine(c.getX() + 2, y, c.getRight() - 2, y, 0.6f);
        g.setColour(Colour(0x10ffffff)); g.drawLine(c.getX() + 2, y + 0.6f, c.getRight() - 2, y + 0.6f, 0.5f);
    }
    g.setColour(Colour(0xff050505)); g.drawRoundedRectangle(c, 2.5f, 0.8f);
    float w = 0.85f + 0.15f * rv.next();
    g.setColour(Colour(0xffefeee8).withAlpha(w)); g.fillRect(c.getX() + 2, c.getCentreY() - 0.9f, c.getWidth() - 4, 1.8f);
    return im;
}

void led(juce::Graphics &g, juce::Point<float> c, float r, float on, Colour col)
{
    on = juce::jlimit(0.0f, 1.0f, on);
    g.setColour(Colour(0xff000000)); g.fillEllipse(c.x - r - 1.2f, c.y - r - 1.2f, 2 * r + 2.4f, 2 * r + 2.4f);
    if (on > 0.01f) {
        for (int i = 5; i >= 1; i--) {
            g.setColour(col.withAlpha(0.06f * on));
            float e = r + (float)i * 1.6f;
            g.fillEllipse(c.x - e, c.y - e, 2 * e, 2 * e);
        }
    }
    auto off = Colour(0xff3a1210).interpolatedWith(col.darker(0.9f), 0.2f);
    auto lit = col.brighter(0.25f);
    juce::ColourGradient lg(off.interpolatedWith(Colour(0xffffe6dc), on * 0.8f), c.x - r * 0.25f, c.y - r * 0.3f,
                            off.interpolatedWith(lit, on), c.x + r, c.y + r, true);
    g.setGradientFill(lg); g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour(Colour(0x50ffffff)); g.fillEllipse(c.x - r * 0.55f, c.y - r * 0.65f, r * 0.55f, r * 0.4f);
}

void screw(juce::Graphics &g, juce::Point<float> c, float r, float angle)
{
    juce::Rectangle<float> e(c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour(Colour(0xa0000000)); g.fillEllipse(e.expanded(1.2f).translated(0, 0.8f));
    juce::ColourGradient m(Colour(0xff8e9094), e.getX() + r * 0.5f, e.getY() + r * 0.4f, Colour(0xff1e1f21), e.getRight(), e.getBottom(), true);
    g.setGradientFill(m); g.fillEllipse(e);
    g.setColour(Colour(0xff0b0b0c)); g.drawEllipse(e, 0.7f);
    float dx = std::cos(angle) * r * 0.62f, dy = std::sin(angle) * r * 0.62f;
    g.setColour(Colour(0xff0e0e0f)); g.drawLine(c.x - dx, c.y - dy, c.x + dx, c.y + dy, r * 0.32f);
    g.drawLine(c.x + dy, c.y - dx, c.x - dy, c.y + dx, r * 0.32f);
}

} // namespace fb_art
