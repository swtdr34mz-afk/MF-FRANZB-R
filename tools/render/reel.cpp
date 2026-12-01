/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The sound demo as a reel: about 40 seconds at one tempo, a cut every bar or two, every cut a drastic change (a kit,
 * a drop, a knob turned all the way), the picture punching with the kick, big words popping in. The panel is filmed
 * frame by frame as the plugin plays.
 *   fb_reel out-dir [v|h]        v: 1080 x 1920 (Shorts, Reels), h: 1920 x 1080                              */
#include "../../src/PluginEditor.h"
#include <cstdio>
#include <cmath>
#include <iostream>
#include <cstring>

namespace {
constexpr int SR = 48000, FPS = 30, SPF = SR / FPS;
constexpr float BPM = 132.0f;
using R = juce::Rectangle<float>;

struct Ramp { int param; float from, to, b0, b1; };          /* bars within the shot */
struct Shot {
    int bars, kit, pattern;
    R camV, camH;
    std::vector<Ramp> ramps;
    juce::uint32 mutes;
    const char *word;                                          /* the big word (null: none) */
    float shuffle = 0.0f;
    bool fill = false;
};

juce::uint32 onlyThese(std::initializer_list<int> keep)
{
    juce::uint32 m = 0x3fffu;
    for (int i : keep) m &= ~(1u << i);
    return m;
}

/* the places: vertical frames (9:16) and wide ones (16:9) */
const R V_BD{ 95, 0, 560, 996 }, V_SD{ 482, 0, 560, 996 }, V_MID{ 820, 0, 560, 996 }, V_TOMS{ 1150, 0, 560, 996 },
        V_RIGHT{ 1316, 154, 560, 996 }, V_STEPS{ 150, 154, 560, 996 }, V_WIDE{ 614, 0, 647, 1150 }, V_LEFT{ 0, 0, 600, 1067 };
/* macros: one knob, close enough to see it turn */
const R V_M_PITCH{ 147, 201, 300, 533 }, V_M_DIST{ 850, 617, 300, 533 }, V_M_SDTONE{ 544, 336, 300, 533 }, V_M_CP{ 1061, 201, 300, 533 },
        H_M_PITCH{ 60, 330, 480, 270 }, H_M_DIST{ 760, 860, 480, 270 }, H_M_SDTONE{ 450, 470, 480, 270 }, H_M_CP{ 970, 330, 480, 270 };
const R H_BD{ 0, 245, 830, 467 }, H_SD{ 350, 245, 830, 467 }, H_MID{ 690, 245, 830, 467 }, H_TOMS{ 1046, 245, 830, 467 },
        H_RIGHT{ 1100, 560, 776, 437 }, H_STEPS{ 200, 470, 1250, 703 }, H_WIDE{ 0, 0, 1876, 1055 }, H_CLOSE{ 120, 300, 560, 315 };

const int BUILD = 63;                                         /* a pattern of its own: the snare roll building up */

std::vector<Shot> shots()
{
    return {
        { 1, 1, 0, V_M_PITCH, H_M_PITCH, { { P_BD1_PITCH, 0.0f, 1.0f, 0.0f, 0.9f }, { P_BD1_DECAY, 0.25f, 0.9f, 0.0f, 0.9f } }, onlyThese({ I_BD1 }), "NO SAMPLES." },
        { 2, 1, 6, V_WIDE, H_WIDE, {}, 0, "FREE DRUM VST" },
        { 1, 1, 6, V_M_DIST, H_M_DIST, { { P_DRIVE, 0.45f, 1.0f, 0.0f, 0.7f }, { P_BD_DIST, 0.5f, 1.0f, 0.0f, 0.7f } }, 0, "DRIVE IT" },
        { 1, 1, 15, V_TOMS, H_TOMS, {}, 0, nullptr },
        { 2, 4, 3, V_M_SDTONE, H_M_SDTONE, { { P_SD_TONE, 0.3f, 0.95f, 0.0f, 1.0f }, { P_SD_TONE, 0.95f, 0.35f, 1.0f, 1.9f } }, 0, "EBM" },
        { 2, 2, 2, V_BD, H_BD, { { P_BD2_DECAY, 0.4f, 1.0f, 0.0f, 1.2f }, { P_BD2_TUNE, 0.45f, 0.1f, 0.8f, 1.9f } }, 0, "ELECTRO BOOM" },
        { 1, 2, 2, V_STEPS, H_STEPS, {}, onlyThese({ I_HH, I_OH, I_CB, I_CL }), "DROP" },
        { 2, 9, 9, V_TOMS, H_TOMS, { { P_HTC_TUNE, 0.3f, 1.0f, 0.0f, 1.0f }, { P_MTC_TUNE, 1.0f, 0.3f, 0.5f, 1.5f }, { P_LTC_DECAY, 0.3f, 1.0f, 1.0f, 1.9f } }, 0, "TOMS = CONGAS" },
        { 2, 11, 7, V_M_CP, H_M_CP, { { P_CP_FILTER, 0.1f, 1.0f, 0.0f, 0.9f }, { P_CP_FILTER, 1.0f, 0.2f, 0.9f, 1.6f }, { P_CP_DECAY, 0.4f, 1.0f, 1.0f, 1.9f } }, 0, "ACID" },
        { 1, 0, BUILD, V_STEPS, H_STEPS, { { P_SD_TUNE, 0.3f, 1.0f, 0.0f, 1.0f } }, 0, "ROLLS & FLAMS" },
        { 2, 7, 6, V_WIDE, H_WIDE, { { P_CP_TRIG, 0.4f, 1.0f, 0.0f, 1.5f } }, 0, "INDUSTRIAL" },
        { 2, 5, 5, V_RIGHT, H_RIGHT, { { P_SHUFFLE, 0.0f, 0.7f, 0.0f, 1.6f } }, 0, "SHUFFLE", 0.0f },
        { 2, 0, 0, V_LEFT, H_WIDE, {}, 0, "64 PATTERNS \xc2\xb7 12 KITS", 0.0f, true },
    };
}

void buildPattern(fb_pattern_t &p)
{
    std::memset(&p, 0, sizeof p);
    p.len = 16;
    for (int k = 0; k < 16; k++) {
        int roll = k < 4 ? RL_NONE : k < 8 ? RL_2 : k < 12 ? RL_3 : RL_4;
        p.steps[k][I_SD] = (uint8_t)(ST_ON | (roll << ST_ROLL_SHIFT) | (k >= 12 ? ST_ACC : 0));
        if (k % 4 == 0) p.steps[k][I_BD1] = ST_ON;
        p.steps[k][I_HH] = k % 2 == 0 ? ST_ON : 0;
    }
    p.steps[15][I_CY] = ST_ON | ST_ACC;
}

float ease(float t) { t = juce::jlimit(0.0f, 1.0f, t); return t * t * (3.0f - 2.0f * t); }

void setParam(FbProcessor &p, int i, float v)
{
    auto *pr = p.param(i);
    pr->setValueNotifyingHost(pr->convertTo0to1(v));
}
} // namespace

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "reel");
    dir.createDirectory();
    const bool vertical = !(argc > 2 && juce::String(argv[2]) == "h");
    const int VW = vertical ? 1080 : 1920, VH = vertical ? 1920 : 1080;

    FbProcessor proc;
    proc.prepareToPlay(SR, SPF);
    proc.selected.store(I_BD1);
    buildPattern(proc.patterns()[BUILD]);
    FbEditor ed(proc);
    auto &panel = ed.getPanel();
    panel.setTransform({});
    double tMs = 0;
    fb_ui::Panel::clock = [&] { return (juce::uint32)(100000 + tMs); };
    setParam(proc, P_TEMPO, (BPM - 40.0f) / 210.0f);

    const auto S = shots();
    const double spBar = 4 * 60.0 / BPM * SR, spBeat = spBar / 4;
    std::vector<long long> start;
    int totalBars = 0;
    for (auto &s : S) { start.push_back((long long)std::llround(totalBars * spBar)); totalBars += s.bars; }
    const long long total = (long long)std::llround(totalBars * spBar), end = total + (long long)(2.2 * SR);
    const int frames = (int)(end / SPF);

    juce::String ff = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s " + juce::String(VW) + "x" + juce::String(VH) +
                      " -r " + juce::String(FPS) + " -i - -c:v libx264 -preset veryfast -crf 17 -pix_fmt yuv420p \"" +
                      dir.getChildFile("frames.mp4").getFullPathName() + "\"";
    FILE *pipe = popen(ff.toRawUTF8(), "w");
    if (!pipe) { std::cerr << "no ffmpeg\n"; return 1; }

    juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), SPF);
    juce::MidiBuffer midi;
    std::vector<float> L, Rr;
    juce::Image frame(juce::Image::RGB, VW, VH, true);
    std::vector<juce::uint8> rgb((size_t)VW * VH * 3);
    auto &F = fb_ui::Fonts::get();
    int cur = -1;
    long long cutAt = 0;

    for (int f = 0; f < frames; f++) {
        long long s0 = (long long)f * SPF;
        tMs = (double)s0 * 1000.0 / SR;
        int si = 0;
        while (si + 1 < (int)S.size() && s0 >= start[(size_t)si + 1]) si++;
        bool over = s0 >= total;
        /* the next shot's pattern, asked a frame early (it starts on the bar) */
        if (!over && si + 1 < (int)S.size() && s0 + SPF >= start[(size_t)si + 1] && s0 < start[(size_t)si + 1])
            proc.patternRequest.store(S[(size_t)si + 1].pattern);
        if (!over && si != cur) {
            cur = si;
            cutAt = s0;
            auto &s = S[(size_t)si];
            proc.setCurrentProgram(s.kit);
            setParam(proc, P_SHUFFLE, s.shuffle);
            proc.muteMask.store(s.mutes);
            if (si == 0) { proc.patternRequest.store(s.pattern); proc.runRequest.store(1); }
        }
        if (over && cur >= 0 && proc.running.load()) proc.runRequest.store(0);
        auto &s = S[(size_t)std::min(cur, (int)S.size() - 1)];
        float bar = (float)((double)(s0 - start[(size_t)std::min(cur, (int)S.size() - 1)]) / spBar);
        if (!over) {
            for (auto &r : s.ramps)
                if (bar >= r.b0 - 0.03f && bar <= r.b1 + 0.03f) {
                    setParam(proc, r.param, r.from + (r.to - r.from) * ease((bar - r.b0) / (r.b1 - r.b0)));
                    panel.touched(r.param);
                }
            static int filled = -1;
            if (s.fill && filled != cur && bar > (float)s.bars - 1.6f) { proc.fillRequest.store(1); filled = cur; }
        }
        buf.clear();
        proc.processBlock(buf, midi);
        for (int i = 0; i < SPF; i++) { L.push_back(buf.getSample(0, i)); Rr.push_back(buf.getSample(buf.getNumChannels() > 1 ? 1 : 0, i)); }
        panel.refresh();

        /* the camera: cut hard to the shot's place, punch in with every beat, drift a little */
        R cam = vertical ? s.camV : s.camH;
        double beatPh = std::fmod((double)s0 / spBeat, 1.0);
        float punch = over ? 0.0f : 0.045f * (float)std::exp(-beatPh * 7.0);
        float sinceCut = (float)(s0 - cutAt) / SR;
        float settle = 0.10f * std::exp(-sinceCut * 6.0f);          /* (each cut lands a little zoomed and settles) */
        float k = 1.0f + punch + settle;
        float dr = (float)f / FPS;
        cam = cam.withSizeKeepingCentre(cam.getWidth() / k, cam.getHeight() / k).translated(std::sin(dr * 0.7f) * 5.0f, std::cos(dr * 0.5f) * 4.0f);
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
            /* the cut's flash */
            if (sinceCut < 0.12f && cur > 0 && !over) { g.setColour(juce::Colours::white.withAlpha(0.45f * (1.0f - sinceCut / 0.12f))); g.fillAll(); }
            /* the word: pops in big, shrinks to size, stays the first bar */
            if (s.word && !over && sinceCut < (float)(spBar / SR) * 0.95f) {
                float pop = 1.0f + 0.35f * std::exp(-sinceCut * 14.0f);
                float a = juce::jlimit(0.0f, 1.0f, std::min(sinceCut / 0.06f, ((float)(spBar / SR) * 0.95f - sinceCut) / 0.15f));
                float h = (vertical ? 118.0f : 120.0f) * pop;
                juce::String w = juce::String::fromUTF8(s.word);
                auto font = F.heavy(h);
                float tw = juce::GlyphArrangement::getStringWidth(font, w);
                if (tw > (float)VW * 0.9f) { h *= (float)VW * 0.9f / tw; font = F.heavy(h); tw = juce::GlyphArrangement::getStringWidth(font, w); }
                float cy = vertical ? (float)VH * 0.17f : (float)VH * 0.18f;
                juce::Rectangle<float> box((float)VW * 0.5f - tw * 0.5f - 28, cy - h * 0.6f, tw + 56, h * 1.2f);
                g.setColour(juce::Colours::black.withAlpha(0.72f * a)); g.fillRoundedRectangle(box, 14.0f);
                g.setColour(juce::Colour(0xffff3b2a).withAlpha(a)); g.fillRect(box.getX(), box.getBottom() - 8, box.getWidth(), 8.0f);
                g.setFont(font); g.setColour(juce::Colours::white.withAlpha(a));
                g.drawText(w, box, juce::Justification::centred);
            }
            /* the name, always, on a dark band at the bottom; the end: where to get it */
            {
                float bh = vertical ? 260.0f : 110.0f;
                juce::ColourGradient band(juce::Colours::transparentBlack, 0, (float)VH - bh, juce::Colours::black.withAlpha(0.8f), 0, (float)VH, false);
                g.setGradientFill(band); g.fillRect(0.0f, (float)VH - bh, (float)VW, bh);
                g.setFont(F.heavy(vertical ? 52.0f : 36.0f));
                g.setColour(juce::Colours::white.withAlpha(0.95f));
                g.drawText(juce::String::fromUTF8("MF-Franzb\xc3\xa4r"), 0, VH - (vertical ? 170 : 62), VW, 60, juce::Justification::centred);
                g.setFont(F.label(vertical ? 30.0f : 22.0f));
                g.setColour(juce::Colour(0xffff3b2a));
                g.drawText("free drum computer VST", 0, VH - (vertical ? 112 : 30), VW, 36, juce::Justification::centred);
            }
            if (s0 >= total - (long long)(spBar * 1.0)) {
                float t = (float)(s0 - (total - (long long)spBar)) / SR;
                float a = juce::jlimit(0.0f, 1.0f, t / 0.25f);
                g.setColour(juce::Colours::black.withAlpha(0.78f * a)); g.fillAll();
                g.setColour(juce::Colours::white.withAlpha(a));
                g.setFont(F.heavy(vertical ? 110.0f : 104.0f));
                g.drawText(juce::String::fromUTF8("MF-Franzb\xc3\xa4r"), 0, VH / 2 - 260, VW, 130, juce::Justification::centred);
                g.setColour(juce::Colour(0xffff3b2a).withAlpha(a));
                g.setFont(F.heavy(vertical ? 70.0f : 64.0f));
                g.drawText("100% FREE", 0, VH / 2 - 110, VW, 90, juce::Justification::centred);
                g.setColour(juce::Colours::white.withAlpha(0.9f * a));
                g.setFont(F.label(vertical ? 40.0f : 38.0f));
                g.drawText("VST3 / AU / LV2  -  Win / Mac / Linux", 0, VH / 2 + 10, VW, 60, juce::Justification::centred);
                g.drawText("swtdr34mz-afk.github.io", 0, VH / 2 + 90, VW, 60, juce::Justification::centred);
            }
        }
        {
            juce::Image::BitmapData bd(frame, juce::Image::BitmapData::readOnly);
            for (int y = 0; y < VH; y++) {
                const juce::uint8 *row = bd.getLinePointer(y);
                juce::uint8 *o = rgb.data() + (size_t)y * VW * 3;
                for (int x = 0; x < VW; x++) {
                    auto *p = (const juce::PixelRGB *)(row + x * bd.pixelStride);
                    o[x * 3] = p->getRed(); o[x * 3 + 1] = p->getGreen(); o[x * 3 + 2] = p->getBlue();
                }
            }
        }
        fwrite(rgb.data(), 1, rgb.size(), pipe);
    }
    pclose(pipe);
    float pk = 1e-6f;
    for (size_t i = 0; i < L.size(); i++) pk = std::max(pk, std::max(std::abs(L[i]), std::abs(Rr[i])));
    float g = 0.80f / pk;
    for (size_t i = 0; i < L.size(); i++) { L[i] *= g; Rr[i] *= g; }
    {
        juce::File wf = dir.getChildFile("audio.wav");
        wf.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os(wf.createOutputStream().release());
        std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(os.get(), SR, 2, 24, {}, 0));
        if (w) { os.release(); const float *ch[2] = { L.data(), Rr.data() }; w->writeFromFloatArrays(ch, 2, (int)L.size()); }
    }
    std::cout << "frames " << frames << " (" << (double)frames / FPS << " s), bars " << totalBars << "\n";
    fb_ui::Panel::clock = nullptr;
    return 0;
}
