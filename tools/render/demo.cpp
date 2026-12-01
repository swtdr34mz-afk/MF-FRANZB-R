/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The sound demo as a film: the plugin plays its kits and patterns on its own clock while the panel is filmed frame
 * by frame (the LEDs, the steps, the display, the knobs turning as they are played), a camera gliding to where it
 * happens, a title for each part. The frames go to ffmpeg as raw RGB; the sound to a WAV; chapters to a text file.
 *   fb_demo out-dir                       (then: ffmpeg muxes out-dir/frames.mp4 and out-dir/audio.wav)  */
#include "../../src/PluginEditor.h"
#include <cstdio>
#include <cmath>
#include <iostream>

namespace {
constexpr int SR = 48000, FPS = 30, VW = 1920, VH = 1080, SPF = SR / FPS;

/* the panel's places (its own units), as camera frames of 16:9 */
const juce::Rectangle<float> WIDE{ 0, 0, 1876, 1055 };
const juce::Rectangle<float> Z_BD{ 0, 245, 830, 467 };
const juce::Rectangle<float> Z_SD{ 350, 245, 830, 467 };
const juce::Rectangle<float> Z_MID{ 690, 245, 830, 467 };
const juce::Rectangle<float> Z_TOMS{ 1046, 245, 830, 467 };
const juce::Rectangle<float> Z_STEPS{ 200, 470, 1250, 703 };
const juce::Rectangle<float> Z_MIX{ 0, 690, 820, 461 };

struct Ramp { int param; float from, to, b0, b1; };
struct Part {
    const char *title, *sub;
    int kit, pattern;
    float bpm;
    int bars;
    float shuffle;
    juce::Rectangle<float> zoom;
    std::vector<Ramp> ramps;
    bool fill;
    juce::uint32 mutes;
};

juce::uint32 onlyThese(std::initializer_list<int> keep)
{
    juce::uint32 m = 0x3fffu;
    for (int i : keep) m &= ~(1u << i);
    return m;
}

const std::vector<Part> &parts()
{
    static const std::vector<Part> p = {
        { "MF-Franzb\xc3\xa4r", "FRANZ CLASSIC \xc2\xb7 TECHNO \xc2\xb7 128 BPM", 0, 0, 128, 8, 0, WIDE, {}, true, 0 },
        { "BD1 - the kick", "ATTACK \xc2\xb7 DECAY \xc2\xb7 PITCH \xc2\xb7 DIST", 1, 0, 130, 8, 0, Z_BD,
          { { P_BD1_DECAY, 0.30f, 0.85f, 0.5f, 3.5f }, { P_BD1_DECAY, 0.85f, 0.45f, 3.5f, 7.0f }, { P_BD1_PITCH, 0.35f, 0.80f, 1.5f, 5.0f },
            { P_BD1_ATTACK, 0.45f, 0.95f, 4.0f, 6.5f }, { P_BD_DIST, 0.30f, 0.80f, 5.0f, 7.8f } }, false, onlyThese({ I_BD1, I_HH, I_OH }) },
        { "Hard Techno", "HARD TECHNO \xc2\xb7 136 BPM", 1, 6, 136, 8, 0, WIDE,
          { { P_DRIVE, 0.45f, 0.85f, 1.0f, 5.0f }, { P_HH_DECAY, 0.20f, 0.45f, 4.0f, 7.0f } }, true, 0 },
        { "EBM", "EBM B\xc3\x84R \xc2\xb7 122 BPM", 4, 3, 122, 8, 0, Z_SD,
          { { P_SD_TONE, 0.36f, 0.75f, 1.0f, 4.5f }, { P_SD_SNAPPY, 0.82f, 0.50f, 4.5f, 7.5f } }, true, 0 },
        { "Electro", "ELECTRO 83 \xc2\xb7 BD2 \xc2\xb7 116 BPM", 6, 2, 116, 8, 0, Z_BD,
          { { P_BD2_DECAY, 0.50f, 0.92f, 0.5f, 4.0f }, { P_BD2_TUNE, 0.35f, 0.18f, 3.0f, 6.5f } }, true, 0 },
        { "Breaks", "HOUSE PUNCH \xc2\xb7 SD TUNE & SNAPPY \xc2\xb7 132 BPM", 3, 4, 132, 8, 0, Z_SD,
          { { P_SD_TUNE, 0.50f, 0.82f, 0.5f, 3.5f }, { P_SD_TUNE, 0.82f, 0.42f, 3.5f, 7.0f }, { P_SD_SDECAY, 0.46f, 0.78f, 3.0f, 7.0f } }, true, 0 },
        { "Conga Rave", "TOMS AS CONGAS \xc2\xb7 124 BPM", 9, 9, 124, 8, 0, Z_TOMS,
          { { P_HTC_TUNE, 0.60f, 0.82f, 1.0f, 4.0f }, { P_LTC_DECAY, 0.52f, 0.85f, 3.5f, 7.0f } }, true, 0 },
        { "Acid House", "CLAP FILTER & DECAY \xc2\xb7 124 BPM", 11, 7, 124, 8, 0, Z_MID,
          { { P_CP_FILTER, 0.56f, 0.88f, 0.5f, 3.5f }, { P_CP_FILTER, 0.88f, 0.40f, 3.5f, 6.5f }, { P_CP_DECAY, 0.56f, 0.85f, 5.0f, 7.5f } }, true, 0 },
        { "Industrial", "INDUSTRIAL \xc2\xb7 140 BPM", 7, 6, 140, 8, 0, Z_STEPS,
          { { P_CP_TRIG, 0.6f, 1.0f, 2.0f, 5.0f } }, true, 0 },
        { "Dub Techno", "THE MIXER \xc2\xb7 120 BPM", 8, 8, 120, 8, 0, Z_MIX,
          { { P_PAN + I_RS, -0.6f, 0.7f, 0.5f, 6.0f }, { P_LEVEL + I_OH, 0.70f, 0.95f, 3.0f, 6.0f }, { P_PAN + I_CY, 0.3f, -0.5f, 4.0f, 7.5f } }, true, 0 },
        { "Rolling", "32 STEPS \xc2\xb7 A/B \xc2\xb7 132 BPM", 0, 13, 132, 8, 0, Z_STEPS, {}, false, 0 },
        { "Minimal", "MINIMAL CLICK \xc2\xb7 SHUFFLE \xc2\xb7 124 BPM", 5, 5, 124, 8, 0.2f, WIDE,
          { { P_SHUFFLE, 0.2f, 0.55f, 1.0f, 6.0f } }, true, 0 },
        { "Tom Fill", "FRANZ CLASSIC \xc2\xb7 128 BPM", 0, 15, 128, 4, 0, WIDE, {}, false, 0 },
    };
    return p;
}

float ease(float t) { t = juce::jlimit(0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }

juce::Rectangle<float> lerp(juce::Rectangle<float> a, juce::Rectangle<float> b, float t)
{
    return { a.getX() + (b.getX() - a.getX()) * t, a.getY() + (b.getY() - a.getY()) * t,
             a.getWidth() + (b.getWidth() - a.getWidth()) * t, a.getHeight() + (b.getHeight() - a.getHeight()) * t };
}

void setParam(FbProcessor &p, int i, float v)
{
    auto *pr = p.param(i);
    pr->setValueNotifyingHost(pr->convertTo0to1(v));
}

void writeWav(const juce::File &f, const std::vector<float> &l, const std::vector<float> &r)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
    std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), SR, 2, 24, {}, 0));
    if (!w) return;
    os.release();
    const float *ch[2] = { l.data(), r.data() };
    w->writeFromFloatArrays(ch, 2, (int)l.size());
}

juce::String stamp(double s) { int t = (int)std::floor(s); return juce::String(t / 60) + ":" + juce::String(t % 60).paddedLeft('0', 2); }
} // namespace

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "demo");
    dir.createDirectory();
    int maxFrames = argc > 2 ? juce::String(argv[2]).getIntValue() : 1 << 30;

    FbProcessor proc;
    proc.prepareToPlay(SR, SPF);
    proc.selected.store(I_BD1);
    FbEditor ed(proc);
    auto &panel = ed.getPanel();
    panel.setTransform({});
    double tMs = 0;
    fb_ui::Panel::clock = [&] { return (juce::uint32)(100000 + tMs); };

    /* the timeline: each part's first sample */
    const auto &P = parts();
    std::vector<long long> start;
    long long total = 0;
    for (auto &p : P) { start.push_back(total); total += (long long)std::llround(p.bars * 4 * 60.0 / p.bpm * SR); }
    const long long tail = 7 * SR, end = total + tail;
    const int frames = (int)std::min<long long>(maxFrames, end / SPF);

    juce::String ff = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String(VW) + "x" + juce::String(VH) +
                      " -r " + juce::String(FPS) + " -i - -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p \"" +
                      dir.getChildFile("frames.mp4").getFullPathName() + "\"";
    FILE *pipe = popen(ff.toRawUTF8(), "w");
    if (!pipe) { std::cerr << "no ffmpeg\n"; return 1; }

    juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), SPF);
    juce::MidiBuffer midi;
    std::vector<float> L, R;
    juce::Image frame(juce::Image::RGB, VW, VH, true);
    std::vector<juce::uint8> rgb((size_t)VW * VH * 3);
    auto &F = fb_ui::Fonts::get();
    int cur = -1;
    juce::String chapters;

    for (int f = 0; f < frames; f++) {
        long long s0 = (long long)f * SPF;
        tMs = (double)s0 * 1000.0 / SR;
        /* which part; its changes at its first frame (the pattern asked for a frame early: it starts on the bar) */
        int pi = 0;
        while (pi + 1 < (int)P.size() && s0 >= start[(size_t)pi + 1]) pi++;
        if (s0 >= total) pi = (int)P.size();
        if (pi < (int)P.size() && pi + 1 < (int)P.size() && s0 + SPF >= start[(size_t)pi + 1] && s0 < start[(size_t)pi + 1])
            proc.patternRequest.store(P[(size_t)pi + 1].pattern);
        if (pi != cur && pi < (int)P.size()) {
            cur = pi;
            auto &p = P[(size_t)pi];
            proc.setCurrentProgram(p.kit);
            setParam(proc, P_TEMPO, (p.bpm - 40.0f) / 210.0f);
            setParam(proc, P_SHUFFLE, p.shuffle);
            proc.muteMask.store(p.mutes);
            if (pi == 0) { proc.patternRequest.store(p.pattern); proc.runRequest.store(1); }
            chapters << stamp((double)start[(size_t)pi] / SR) << " " << juce::String::fromUTF8(p.title) << " - " << juce::String::fromUTF8(p.sub) << "\n";
        }
        if (pi >= (int)P.size() && cur < (int)P.size()) { cur = (int)P.size(); proc.runRequest.store(0); }
        float bar = 0.0f;
        if (cur < (int)P.size()) {
            auto &p = P[(size_t)cur];
            double spBar = 4 * 60.0 / p.bpm * SR;
            bar = (float)((double)(s0 - start[(size_t)cur]) / spBar);
            for (auto &r : p.ramps)
                if (bar >= r.b0 - 0.05f && bar <= r.b1 + 0.05f) {
                    float t = ease((bar - r.b0) / (r.b1 - r.b0));
                    setParam(proc, r.param, r.from + (r.to - r.from) * t);
                    panel.touched(r.param);
                }
            if (p.fill && (int)std::floor(bar) == p.bars - 2 && bar - std::floor(bar) > 0.5f && bar - std::floor(bar) < 0.5f + 1.0f / 60.0f)
                proc.fillRequest.store(1);
        }
        /* the sound of this frame */
        buf.clear();
        proc.processBlock(buf, midi);
        for (int i = 0; i < SPF; i++) { L.push_back(buf.getSample(0, i)); R.push_back(buf.getSample(buf.getNumChannels() > 1 ? 1 : 0, i)); }
        panel.refresh();

        /* the camera: wide for the part's first bar, then to its place, back during its last bar */
        juce::Rectangle<float> cam = WIDE;
        if (cur < (int)P.size()) {
            auto &p = P[(size_t)cur];
            float in = ease((bar - 0.6f) / 1.2f), out = ease((bar - ((float)p.bars - 1.3f)) / 1.1f);
            float t = in * (1.0f - out);
            cam = lerp(WIDE, p.zoom, t);
            /* a slow drift, so it never stands still */
            float dr = (float)f / (float)FPS;
            cam = cam.translated(std::sin(dr * 0.21f) * 6.0f, std::cos(dr * 0.17f) * 4.0f).expanded(-6.0f);
        }
        cam = cam.constrainedWithin({ 0, 0, 1876, 1150 });
        {
            juce::Graphics g(frame);
            g.fillAll(juce::Colours::black);
            float sc = (float)VW / cam.getWidth();
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.addTransform(juce::AffineTransform::translation(-cam.getX(), -cam.getY()).scaled(sc));
                panel.paintEntireComponent(g, true);
            }
            /* the titles */
            double inPart = cur < (int)P.size() ? (double)(s0 - start[(size_t)cur]) / SR : 0;
            if (cur == 0 && inPart < 6.5) {
                float a = (float)juce::jlimit(0.0, 1.0, std::min(inPart / 0.8, (6.5 - inPart) / 0.8));
                g.setColour(juce::Colours::black.withAlpha(0.55f * a)); g.fillAll();
                g.setColour(juce::Colours::white.withAlpha(a));
                g.setFont(F.heavy(120.0f));
                g.drawText(juce::String::fromUTF8("MF-Franzb\xc3\xa4r"), 0, VH / 2 - 130, VW, 140, juce::Justification::centred);
                g.setFont(F.label(34.0f));
                g.setColour(juce::Colours::white.withAlpha(0.85f * a));
                g.drawText("analogue drum computer  -  VST3 / AU / LV2  -  free", 0, VH / 2 + 20, VW, 50, juce::Justification::centred);
                g.setColour(juce::Colour(0xffff3b2a).withAlpha(a));
                g.drawText("sound demo  -  no samples, every hit synthesized", 0, VH / 2 + 80, VW, 50, juce::Justification::centred);
            } else if (cur > 0 && cur < (int)P.size() && inPart < 5.0) {
                auto &p = P[(size_t)cur];
                float a = (float)juce::jlimit(0.0, 1.0, std::min((inPart - 0.3) / 0.5, (5.0 - inPart) / 0.6));
                juce::Rectangle<float> box(60, VH - 210, 760, 130);
                g.setColour(juce::Colours::black.withAlpha(0.62f * a)); g.fillRoundedRectangle(box, 10.0f);
                g.setColour(juce::Colour(0xffff3b2a).withAlpha(a)); g.fillRect(box.getX(), box.getY() + 18, 5.0f, box.getHeight() - 36);
                g.setColour(juce::Colours::white.withAlpha(a)); g.setFont(F.heavy(52.0f));
                g.drawText(juce::String::fromUTF8(p.title), box.reduced(30, 14).withHeight(64), juce::Justification::centredLeft);
                g.setColour(juce::Colours::white.withAlpha(0.8f * a)); g.setFont(F.label(26.0f));
                g.drawText(juce::String::fromUTF8(p.sub), box.reduced(30, 14).withTrimmedTop(66), juce::Justification::centredLeft);
            }
            if (s0 >= total) {
                double t = (double)(s0 - total) / SR;
                float a = (float)juce::jlimit(0.0, 1.0, t / 1.0);
                g.setColour(juce::Colours::black.withAlpha(0.7f * a)); g.fillAll();
                g.setColour(juce::Colours::white.withAlpha(a)); g.setFont(F.heavy(96.0f));
                g.drawText(juce::String::fromUTF8("MF-Franzb\xc3\xa4r"), 0, 260, VW, 120, juce::Justification::centred);
                g.setFont(F.label(36.0f));
                const char *l[3] = { "free download   swtdr34mz-afk.github.io", "discord   discord.gg/38wPnGZb7", "support   ko-fi.com/swtdr34mz" };
                for (int i = 0; i < 3; i++) g.drawText(l[i], 0, 460 + i * 70, VW, 50, juce::Justification::centred);
            }
            if (!(cur == 0 && inPart < 6.5)) {
                g.setColour(juce::Colours::white.withAlpha(0.55f)); g.setFont(F.label(22.0f));
                g.drawText("swtdr34mz", VW - 260, VH - 54, 220, 30, juce::Justification::centredRight);
            }
        }
        {
            juce::Image::BitmapData bd(frame, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < VH; y++)
                for (int x = 0; x < VW; x++) {
                    auto c = bd.getPixelColour(x, y);
                    size_t k = ((size_t)y * VW + (size_t)x) * 3;
                    rgb[k] = c.getRed(); rgb[k + 1] = c.getGreen(); rgb[k + 2] = c.getBlue();
                }
        }
        fwrite(rgb.data(), 1, rgb.size(), pipe);
        if (f % 300 == 0) std::cerr << "frame " << f << "/" << frames << "\n";
    }
    pclose(pipe);
    /* the sound: its peak at -2 dBFS */
    float pk = 1e-6f;
    for (size_t i = 0; i < L.size(); i++) pk = std::max(pk, std::max(std::abs(L[i]), std::abs(R[i])));
    float g = 0.80f / pk;           /* (-2 dBFS: room for the inter-sample peaks) */
    for (size_t i = 0; i < L.size(); i++) { L[i] *= g; R[i] *= g; }
    writeWav(dir.getChildFile("audio.wav"), L, R);
    dir.getChildFile("chapters.txt").replaceWithText(chapters);
    std::cout << "frames " << frames << ", peak " << pk << ", chapters:\n" << chapters;
    fb_ui::Panel::clock = nullptr;
    return 0;
}
