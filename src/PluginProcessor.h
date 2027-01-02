/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* MF FRANZBAER as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine
 * (dsp/franzbaer.h), its parameters for the host (automation, saved with the project), the kits as the host's programs,
 * MIDI in (the instruments on their General MIDI notes), the patterns saved with the project, the main out and the six
 * single outs of the hardware (BD, SD/RS, HH/CY, CP, TO/CO, CB/CL). */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "franzbaer.h"
#include "presets.h"
#include "SwtdRemote.h"
#include "SwtdDrag.h"
#include "SwtdLink.h"
#include "../common/SwtdUndo.h"
#include "../common/SwtdStems.h"

class FbProcessor : public juce::AudioProcessor, public swtd::stems::Host
{
public:
    /* STEMS: every track as its own WAV, and the mix (common/SwtdStems.h) */
    swtd::stems::Job stemJob() override;
    void stemSetup(juce::AudioProcessor &copy, bool split) override;
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    FbProcessor();
    ~FbProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MF FRANZBAER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return FB_NKITS + (int)userKits.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own kits (SAVE): files in Documents/MF FRANZBAER/Kits, after the factory ones */
    struct UserKit { juce::String name; std::vector<float> v; };
    std::vector<UserKit> userKits;
    static juce::File userFolder();
    void loadUserKits();
    int saveKit(const juce::String &name);

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }

    /* the patterns: the panel writes their bytes directly (a byte is written whole) */
    fb_pattern_t *patterns() { return fb_patterns(engine); }
    /* UNDO | REDO: called ahead of every change of a pattern or the kit (message thread) */
    swtd::History history;
    void beforePattern(int i, const char *what);
    void beforeRecording();
    void beforeKit();
    std::atomic<bool> beat{false};           /* D4WN's BEAT leads: it says when, this machine adds the steps' details (SWTD Link) */

    /* from the panel (the audio thread picks them up) */
    void pad(int inst, float velocity);      /* a hit from the panel (played as from the keys) */
    std::atomic<int> runRequest{-1}, patternRequest{-1}, fillRequest{0}, panicRequest{0};
    std::atomic<int> recordOn{0};
    std::atomic<int> singleOuts{0};          /* 1: groups go to the single outs the host has on; 0: all on the main out */
    std::atomic<juce::uint32> muteMask{0};
    std::atomic<float> uiScale{-1.0f};       /* the window's size (the panel's scale), saved with the project; -1: never set */
    static float lastScale();
    static void rememberScale(float s);
    /* the panel's own state, kept while the window is closed and with the project */
    std::atomic<int> selected{I_BD1}, bank{0}, partB{0};

    /* for the panel (written each block) */
    std::atomic<int> step{-1}, pattern{0}, nextPattern{-1}, running{0}, fillArmed{0};
    std::atomic<float> bpm{125.0f}, meter{0.0f};
    std::atomic<juce::uint32> hits[FB_NINST];

    /* the pattern chosen, rendered offline (the kit as it is, the mutes, the tempo) for dragging into the DAW: its
     * audio and its hits as notes on channel 10 (swtd-drag/). On the message thread. */
    bool dragTake(swtd::drag::Take &t);

    /* the phone remote (swtd-remote/): RUN, the pattern, FILL, the mutes, the mixer and the kits from a phone */
    swtd::remote::Remote remote{ "MF FRANZBAER", juce::Colour(0xffff3b30), this };

private:
    void setupRemote();
    fb_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    float sent[FB_NPARAM];
    int program = 0;
    juce::CriticalSection stateLock;          /* (the patterns while the state is saved or loaded) */
    juce::AbstractFifo padFifo{ 64 };
    std::array<std::pair<int, float>, 64> padQueue;
    juce::CriticalSection padLock;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static BusesProperties buses();
    void handleMidi(const juce::MidiMessage &m);
    bool hostMessage(const juce::MidiMessage &m);
    void writeLink(juce::XmlElement &xml);
    bool leading = false;
    double songPpq = 0.0, beatsASample = 0.0, lastEnd = 0.0;
    double beatNow = 0.0;                    /* (where a note is in the song) */
    swtd::link::LateMidi waiting;
    std::vector<fb_pattern_t> factory;       /* bank 1 as it came: untouched and not used by a host, it is free for one */
    std::atomic<juce::uint32> hostUses{0};   /* the patterns a host has played or written (bit 0: A1) */
    bool freeForHost(int i) const;
    void hitsToMidi(juce::MidiBuffer &out, int at, int n);     /* the hits just rendered, as notes on channel 10 */
    struct NoteOff { int note; juce::int64 due; };
    std::vector<NoteOff> noteOffs;
    juce::int64 sampleClock = 0;
    double rate = 44100.0;
    void sendParams(bool all);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FbProcessor)
};
