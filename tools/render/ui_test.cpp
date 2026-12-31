/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The window's size kept (closed and opened again, with the project, a new instance), the patterns and the panel's
 * state saved with the project, the single outs.
 *   fb_ui_test                                                                                                 */
#include "../../src/PluginEditor.h"
#include "../../common/tools/link_test.h"
#include "../../common/tools/undo_test.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = fb_ui::Panel::W, H = fb_ui::Panel::H;
    juce::MemoryBlock state;
    {
        FbProcessor proc;
        { FbEditor ed(proc); ed.setSize(W, H); }
        { FbEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { FbEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        proc.patterns()[20].steps[3][I_CB] = ST_ON | ST_ACC;
        proc.patterns()[20].len = 12;
        proc.selected.store(I_CP);
        proc.muteMask.store(1u << I_MA);
        proc.getStateInformation(state);
    }
    {
        FbProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        FbEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        check(proc.patterns()[20].steps[3][I_CB] == (ST_ON | ST_ACC) && proc.patterns()[20].len == 12, "a project loaded: its patterns");
        check(proc.selected.load() == I_CP && proc.muteMask.load() == (1u << I_MA), "a project loaded: the instrument chosen, the mutes");
        ed.setSize(W * 9 / 10, H * 9 / 10);
    }
    {
        FbProcessor proc;
        FbEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
        check(proc.patterns()[0].len == 16 && proc.patterns()[0].steps[0][I_BD1] != 0, "a new instance: the factory patterns");
    }
    for (int single = 0; single < 2; single++) {
        /* the outs: every bus switched on (as Bitwig does) - the kick on the main out, unless SINGLE OUTS is on */
        FbProcessor proc;
        auto layout = proc.getBusesLayout();
        for (int b = 1; b < layout.outputBuses.size(); b++) layout.outputBuses.getReference(b) = juce::AudioChannelSet::stereo();
        check(proc.setBusesLayout(layout), "all outs switched on");
        proc.singleOuts.store(single);
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)110), 0);
        float mainPk = 0, bdPk = 0;
        for (int b = 0; b < 8; b++) {
            buf.clear();
            proc.processBlock(buf, midi);
            midi.clear();
            mainPk = std::max(mainPk, buf.getMagnitude(0, 0, 512));
            bdPk = std::max(bdPk, buf.getMagnitude(2, 0, 512));
        }
        if (single) check(bdPk > 0.1f && mainPk < 1e-4f, "SINGLE OUTS: the kick on its own out, not on the main one");
        else check(mainPk > 0.1f && bdPk < 1e-4f, "default: the kick on the main out, all outs on");
    }
    {
        /* the OUTS key beside PHONE: a click switches, its lamp follows, also when a project brings another setting */
        FbProcessor proc;
        FbEditor ed(proc);
        auto &panel = ed.getPanel();
        juce::Component *outs = nullptr;
        for (auto *c : panel.getChildren())
            if (auto *t = dynamic_cast<juce::SettableTooltipClient *>(c); t != nullptr && t->getTooltip().startsWith("OUTS")) outs = c;
        check(outs != nullptr, "OUTS key: on the panel");
        if (outs != nullptr) {
            int touching = 0;
            for (auto *c : panel.getChildren()) touching += c != outs && c->isVisible() && c->getBounds().intersects(outs->getBounds());
            check(touching == 0, "OUTS key: touches nothing");
            auto ms = juce::Desktop::getInstance().getMainMouseSource();
            auto ev = [&](juce::Point<float> at) { return juce::MouseEvent(ms, at, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, outs, outs, juce::Time(), at, juce::Time(), 1, false); };
            auto shot = [&] { return outs->createComponentSnapshot(outs->getLocalBounds()).getPixelAt(16, 16); };
            const auto dark = shot();
            outs->mouseDown(ev({ 20, 15 })); outs->mouseUp(ev({ 20, 15 }));
            check(proc.singleOuts.load() == 1, "OUTS key: a click, and the drums go to their own outs");
            check(shot().getRed() > dark.getRed() + 100, "OUTS key: its lamp is on");
            outs->mouseDown(ev({ 20, 15 })); outs->mouseUp(ev({ 200, 90 }));
            check(proc.singleOuts.load() == 1, "OUTS key: let go beside it, nothing happens");
            outs->mouseDown(ev({ 20, 15 })); outs->mouseUp(ev({ 20, 15 }));
            check(proc.singleOuts.load() == 0 && shot().getRed() < 60, "OUTS key: and back");
        }
    }
    {
        /* the MIDI out: a pad goes out as its General MIDI note on channel 10, and ends; the sequencer's steps too */
        FbProcessor proc;
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(proc.getTotalNumOutputChannels(), 512);
        juce::MidiBuffer midi;
        proc.pad(I_SD, 1.0f);
        buf.clear(); proc.processBlock(buf, midi);
        bool on = false;
        for (const auto m : midi) if (m.getMessage().isNoteOn() && m.getMessage().getNoteNumber() == 38 && m.getMessage().getChannel() == 10) on = true;
        bool off = false;
        for (int b = 0; b < 8 && !off; b++) {
            midi.clear(); buf.clear(); proc.processBlock(buf, midi);
            for (const auto m : midi) if (m.getMessage().isNoteOff() && m.getMessage().getNoteNumber() == 38) off = true;
        }
        check(on && off, "the MIDI out: a pad as note 38 on channel 10, and its end");
        midi.clear();
        midi.addEvent(juce::MidiMessage::noteOn(10, 36, (juce::uint8)100), 0);
        buf.clear(); proc.processBlock(buf, midi);
        bool echo = false;
        for (const auto m : midi) if (m.getMessage().isNoteOn()) echo = true;
        check(!echo, "the MIDI in is not sent back out");
        proc.runRequest.store(1);
        int notes = 0;
        for (int b = 0; b < 200; b++) {
            midi.clear(); buf.clear(); proc.processBlock(buf, midi);
            for (const auto m : midi) if (m.getMessage().isNoteOn()) notes++;
        }
        check(notes > 10, "the MIDI out: the sequencer's pattern as notes");
    }
    {
        /* the pattern dragged out: audio exactly a pass long, not silent; its hits as notes; the files */
        FbProcessor proc;
        proc.setPlayConfigDetails(0, 2, 48000.0, 512);
        proc.prepareToPlay(48000.0, 512);
        swtd::drag::Take t;
        bool ok = proc.dragTake(t);
        float pk = t.audio.getMagnitude(0, t.audio.getNumSamples());
        const double want = t.beats * 60.0 / t.bpm * 48000.0;
        bool files = swtd::drag::writeWav(juce::File("/tmp/fb-drag.wav"), t) && swtd::drag::writeMidi(juce::File("/tmp/fb-drag.mid"), t);
        std::printf("  drag: %s, %.2f beats at %.0f bpm, peak %.2f, %d notes\n", t.name.toRawUTF8(), t.beats, t.bpm, pk, (int)t.notes.size());
        check(ok && files && pk > 0.05f && !t.notes.empty() && std::abs(t.audio.getNumSamples() - want) <= 1.0,
              "the pattern dragged out: a pass of audio and its notes");
    }
    {
        /* SWTD Link: led by a host = alone; UNDO | REDO */
        auto make = [](int blk) -> std::unique_ptr<juce::AudioProcessor> {
            auto p = std::make_unique<FbProcessor>();
            p->setPlayConfigDetails(0, p->getTotalNumOutputChannels(), 48000.0, blk);
            p->prepareToPlay(48000.0, blk);
            fb_pattern_t a{};
            a.len = 16;
            for (int s = 0; s < 16; s += 4) a.steps[s][I_BD1] = ST_ON | (s == 8 ? ST_ACC : 0);
            a.steps[10][I_BD1] = ST_ON | (RL_3 << ST_ROLL_SHIFT);
            a.steps[4][I_SD] = ST_ON; a.steps[12][I_SD] = ST_ON | (RL_FLAM << ST_ROLL_SHIFT);
            for (int s = 1; s < 16; s += 2) a.steps[s][I_HH] = ST_ON;
            p->patterns()[0] = a;
            auto *sh = p->param(P_SHUFFLE); sh->setValueNotifyingHost(0.6f);
            return p;
        };
        linktest::Machine m{ make, [](juce::AudioProcessor &p, int i) { return (uint32_t)static_cast<FbProcessor &>(p).hits[i].load(); }, FB_NINST, "BEAT" };
        fails += linktest::run(m);
        auto ap = make(512);
        auto &p = static_cast<FbProcessor &>(*ap);
        fails += undotest::run(p.history, p, [&](int s) { p.beforePattern(2, "STEPS"); p.patterns()[2].steps[s][I_CB] ^= ST_ON; },
                               [&](int s) { return (p.patterns()[2].steps[s][I_CB] & ST_ON) != 0; });
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
