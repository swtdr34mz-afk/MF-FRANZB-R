/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
#include "PluginProcessor.h"
#include "SwtdLink.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstring>
#include "SwtdFolder.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String fbValueText(int i, float v)
{
    char t[32];
    fb_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout FbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    float def[FB_NPARAM];
    fb_kit_values(0, def);
    for (int i = 0; i < FB_NPARAM; i++) {
        const fb_param_t *d = fb_param_info(i);
        juce::ParameterID id{ paramId(i), 1 };
        if (d->kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)def[i]));
        } else if (d->kind == PK_SWITCH) {
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, juce::StringArray{ "OFF", "ON" }, def[i] > 0.5f ? 1 : 0));
        } else if (d->kind == PK_BIPOLAR) {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(-1.0f, 1.0f), def[i],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return fbValueText(i, v); })));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), def[i],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return fbValueText(i, v); })));
        }
    }
    return layout;
}

juce::AudioProcessor::BusesProperties FbProcessor::buses()
{
    auto b = BusesProperties().withOutput("Main", juce::AudioChannelSet::stereo(), true);
    for (int g = 0; g < FB_NGROUP; g++) b = b.withOutput(juce::String(FB_GROUP_NAME[g]) + " Out", juce::AudioChannelSet::stereo(), false);
    return b;
}

FbProcessor::FbProcessor() : AudioProcessor(buses()), apvts(*this, nullptr, "FRANZBAER", createLayout())
{
    for (int i = 0; i < FB_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -100.0f;
    }
    for (auto &h : hits) h.store(0);
    engine = fb_new(44100.0f);
    fb_factory_patterns(fb_patterns(engine));
    factory.assign(fb_patterns(engine), fb_patterns(engine) + 16);
    uiScale.store(lastScale());
    loadUserKits();
    setupRemote();
}

/* the phone remote: what a phone on the Wi-Fi gets (the kits are the host's programs: the phone's < >) */
void FbProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    remote.addValue("run", "Play", "PERFORM", K::toggle, [this] { return running.load() ? 1.0f : 0.0f; },
                    [this](float v) { runRequest = v >= 0.5f ? 1 : 0; });
    juce::StringArray pats;
    for (int i = 0; i < FB_NPAT; i++) pats.add(juce::String::charToString((juce::juce_wchar)('A' + i / 16)) + juce::String(i % 16 + 1).paddedLeft('0', 2));
    remote.addValue("pattern", "Pattern", "PERFORM", K::choice, [this] { return (float)pattern.load() / (float)(FB_NPAT - 1); },
                    [this](float v) { patternRequest = juce::jlimit(0, FB_NPAT - 1, juce::roundToInt(v * (FB_NPAT - 1))); },
                    [this, pats] { return pats[juce::jlimit(0, FB_NPAT - 1, pattern.load())]; }, pats);
    remote.addAction("fill", "Fill", "PERFORM", [this] { fillRequest = 1; }, K::pad);
    remote.setLitGetter("fill", [this] { return fillArmed.load() != 0; });
    remote.addAction("panic", "Panic", "PERFORM", [this] { panicRequest = 1; }, K::pad);
    remote.addParam(paramId(P_ACCENT), "Accent", "PERFORM");
    remote.addParam(paramId(P_SHUFFLE), "Shuffle", "PERFORM");
    for (int i = 0; i < FB_NINST; i++)
        remote.addValue("mute" + juce::String(i), FB_INST_NAME[i], "MUTES", K::toggle, [this, i] { return ((muteMask.load() >> i) & 1u) ? 1.0f : 0.0f; },
                        [this, i](float v) {
                            const auto m = muteMask.load();
                            muteMask = v >= 0.5f ? (m | (1u << i)) : (m & ~(1u << i));
                        },
                        [this, i] { return juce::String(((muteMask.load() >> i) & 1u) ? "MUTED" : FB_INST_NAME[i]); });
    for (int i = 0; i < FB_NINST; i++)
        remote.addParam(paramId(P_LEVEL + i), FB_INST_NAME[i], "MIXER", K::fader);
    remote.addParam(paramId(P_DRIVE), "Drive", "MASTER");
    remote.addParam(paramId(P_VOLUME), "Volume", "MASTER");
    remote.addParam(paramId(P_BD_DIST), "BD Dist", "MASTER");
    remote.setStatusGetter([this] {
        return getProgramName(program) + " - " + juce::String(bpm.load(), 1) + " BPM" + (running.load() ? " - PLAYING" : "");
    });
    remote.start();
}

FbProcessor::~FbProcessor() { fb_free(engine); }

/* the size last used, in Documents/MF FRANZBAER/settings.xml: a new instance opens at it */
static juce::File settingsFile() { return FbProcessor::userFolder().getChildFile("settings.xml"); }
juce::File FbProcessor::userFolder()
{
    return swtd::folder::of("MF FRANZBAER");
}
float FbProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        if (xml->hasAttribute("uiScale"))
            return (float)juce::jlimit(0.35, 1.5, xml->getDoubleAttribute("uiScale"));
    return -1.0f;                        /* (never set: the editor opens as large as the screen allows) */
}
void FbProcessor::rememberScale(float s)
{
    juce::XmlElement xml("FBSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiScale", (double)juce::jlimit(0.35f, 1.5f, s));
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

bool FbProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    auto main = layouts.getMainOutputChannelSet();
    if (main != juce::AudioChannelSet::stereo() && main != juce::AudioChannelSet::mono()) return false;
    for (int b = 1; b < layouts.outputBuses.size(); b++) {
        auto s = layouts.getChannelSet(false, b);
        if (!s.isDisabled() && s != juce::AudioChannelSet::stereo()) return false;
    }
    return layouts.inputBuses.isEmpty();
}

void FbProcessor::prepareToPlay(double sampleRate, int)
{
    fb_set_rate(engine, (float)sampleRate);
    rate = sampleRate > 0 ? sampleRate : 44100.0;
    noteOffs.clear();
    noteOffs.reserve(256);
    for (int i = 0; i < FB_NPARAM; i++) sent[i] = -100.0f;
    sendParams(true);
}

void FbProcessor::sendParams(bool all)
{
    for (int i = 0; i < FB_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { fb_param(engine, i, v); sent[i] = v; }
    }
}

/* ------------------------------------------------------------------------------------ MIDI --- */
/* the instruments on the General MIDI drum notes (and the congas on the toms) */
static int noteToInst(int n)
{
    switch (n) {
    case 36: return I_BD1;
    case 35: return I_BD2;
    case 38: case 40: return I_SD;
    case 37: return I_RS;
    case 49: case 51: case 52: case 55: case 57: case 59: return I_CY;
    case 46: return I_OH;
    case 42: case 44: return I_HH;
    case 75: return I_CL;
    case 39: return I_CP;
    case 41: case 43: case 45: case 64: return I_LTC;
    case 47: case 48: case 63: return I_MTC;
    case 50: case 62: return I_HTC;
    case 56: return I_CB;
    case 70: case 69: case 82: return I_MA;
    default: return -1;
    }
}

bool FbProcessor::freeForHost(int i) const
{
    return i != pattern.load() && !(hostUses.load() >> i & 1u) && std::memcmp(&fb_patterns(engine)[i], &factory[(size_t)i], sizeof(fb_pattern_t)) == 0;
}

/* SWTD Link, for a host that leads: every pattern in use (the first 16). The factory's, as long as nobody has touched them, are not:
   else no clip in the host could get a pattern of its own */
void FbProcessor::writeLink(juce::XmlElement &xml)
{
    const auto *pats = fb_patterns(engine);
    const int cur = pattern.load();
    if (cur >= 16 || fb_lead_len(pats[cur].len) == 0) { swtd::link::whole(xml, false); return; }     /* (it plays itself) */
    std::vector<swtd::link::Pattern> ps;
    auto add = [&](int i) {
        const fb_pattern_t p = pats[i];
        const int len = juce::jlimit(1, FB_STEPS, (int)p.len), all = fb_lead_len(len);
        if (all == 0) return;
        swtd::link::Pattern q;
        q.n = i; q.length = all;
        q.name = "A" + juce::String(i + 1);
        bool any = false;
        for (int t = 0; t < FB_NINST; ++t) {
            swtd::link::Row w;
            w.note = FB_GM_NOTE[t];
            for (int s = 0; s < all; ++s) {
                const auto b = p.steps[s % len][t];
                w.steps.push_back(!(b & ST_ON) ? 0 : (b & ST_ACC) ? 127 : 100);
                w.chance.push_back(100);
                any = any || (b & ST_ON);
            }
            q.rows.push_back(w);
        }
        if (any || i == cur) ps.push_back(q);
    };
    add(cur);
    std::vector<int> taken;
    for (int i = 0; i < 16; ++i) {
        if (i == cur || freeForHost(i)) continue;
        if (fb_lead_len(pats[i].len) == 0) taken.push_back(i); else add(i);
    }
    swtd::link::whole(xml, true, ps);
    swtd::link::taken(xml, taken);
}

/* SWTD Link: a voice of one of the patterns as the host has it now, or a pattern copied with everything in it. Where the host's
   grid shows a step several times (a pattern of 12), the place that changed counts, and the others follow it */
bool FbProcessor::hostMessage(const juce::MidiMessage &m)
{
    int pn = 0, note = 0, len = 0;
    juce::uint8 vel[64], prob[64];
    const int kind = swtd::link::readHost(m, pn, note, len, vel, prob, 64);
    if (kind == 0) return false;
    auto *pats = fb_patterns(engine);
    if (kind == 3) { pats[note] = pats[pn]; hostUses.fetch_or(1u << pn | 1u << note); return true; }
    fb_pattern_t &p = pats[pn];
    if (freeForHost(pn)) { std::memset(&p, 0, sizeof(p)); p.len = 16; }     /* (the host took it for an empty one) */
    hostUses.fetch_or(1u << pn);
    const fb_pattern_t was = p;
    const int own = juce::jlimit(1, FB_STEPS, (int)was.len);
    auto cls = [](int v) { return v == 0 ? 0 : v >= 114 ? 2 : 1; };
    for (int t = 0; t < FB_NINST; ++t)
        if (FB_GM_NOTE[t] == note)
            for (int i = 0; i < len; ++i) {
                const auto b = was.steps[i % own][t];
                const int c = cls(vel[i]);
                if (c == (!(b & ST_ON) ? 0 : (b & ST_ACC) ? 2 : 1)) continue;
                p.steps[i % own][t] = (uint8_t)(c == 0 ? b & ~(ST_ON | ST_ACC) : (b & ST_ROLL_MASK) | ST_ON | (c == 2 ? ST_ACC : 0));
            }
    return true;
}

void FbProcessor::handleMidi(const juce::MidiMessage &m)
{
    if (m.isSysEx()) { hostMessage(m); return; }
    if (leading && m.isNoteOn() && fb_host_hit(engine, noteToInst(m.getNoteNumber()), m.getChannel() - 1, beatNow)) {
        hostUses.fetch_or(1u << (m.getChannel() - 1));
        return;
    }
    if (m.isNoteOn()) {
        int i = noteToInst(m.getNoteNumber());
        if (i >= 0) fb_play_hit(engine, i, m.getFloatVelocity(), 0);     /* (not echoed: no loop back to the DAW) */
    } else if (m.isController()) {
        int cc = m.getControllerNumber();
        if (cc == 120 || cc == 123) fb_all_off(engine);
    }
}

void FbProcessor::pad(int inst, float velocity)
{
    const juce::ScopedLock sl(padLock);
    int s1, n1, s2, n2;
    padFifo.prepareToWrite(1, s1, n1, s2, n2);
    if (n1 > 0) padQueue[(size_t)s1] = { inst, velocity };
    else if (n2 > 0) padQueue[(size_t)s2] = { inst, velocity };
    padFifo.finishedWrite(n1 + n2);
}

bool FbProcessor::dragTake(swtd::drag::Take &t)
{
    t.sampleRate = rate > 8000.0 ? rate : 48000.0;
    fb_t *e = fb_new((float)t.sampleRate);
    if (!e) return false;
    for (int i = 0; i < FB_NPARAM; i++) fb_param(e, i, value(i));
    fb_param(e, P_SEQ_MODE, (float)SM_DAW);
    const int pat = juce::jlimit(0, FB_NPAT - 1, pattern.load());
    {
        const juce::ScopedLock sl(stateLock);
        std::memcpy(fb_patterns(e), fb_patterns(engine), sizeof(fb_pattern_t) * FB_NPAT);
    }
    fb_select_pattern(e, pat);
    const juce::uint32 mm = muteMask.load();
    for (int i = 0; i < FB_NINST; i++) fb_set_mute(e, i, (int)((mm >> i) & 1u));
    fb_offline(e, 1);
    /* the tempo: the DAW's (as last seen), or TEMPO's */
    double tempo = bpm.load();
    if (tempo < 20.0 || tempo > 400.0) tempo = fb_tempo_bpm(value(P_TEMPO));
    t.bpm = tempo;
    const int len = juce::jlimit(1, FB_STEPS, (int)fb_patterns(e)[pat].len);
    t.beats = len * 0.25;                       /* (a step: a sixteenth) */
    t.name = juce::String::charToString((juce::juce_wchar)('A' + pat / 16)) + juce::String(pat % 16 + 1).paddedLeft('0', 2);
    t.channel = 10;
    std::vector<fb_event_t> evs(256);
    const double spb = tempo / 60.0 / t.sampleRate;
    const long long total = (long long)std::lround(t.beats * 60.0 / tempo * t.sampleRate);
    double ppq = 0.0;
    long long at = 0;
    fb_take_events(e, evs.data(), (int)evs.size());
    swtd::drag::renderLoop(t, [&](float *L, float *R, int n) {
        fb_transport(e, (float)tempo, ppq, 1);
        float *al[FB_NGROUP] = {}, *ar[FB_NGROUP] = {};
        std::fill(L, L + n, 0.0f);
        std::fill(R, R + n, 0.0f);
        fb_render(e, L, R, al, ar, n);
        int k = fb_take_events(e, evs.data(), (int)evs.size());
        for (int i = 0; i < k; i++) {
            long long when = at + evs[(size_t)i].offset;
            if (when < total || when >= 2 * total) continue;
            swtd::drag::Note nt;
            nt.beat = (double)(when - total) * spb;
            nt.note = FB_GM_NOTE[evs[(size_t)i].inst];
            nt.vel = juce::jlimit(1, 127, (int)std::lround(evs[(size_t)i].velocity * 127.0f));
            nt.len = 0.0625;
            t.notes.push_back(nt);
        }
        ppq += n * spb;
        at += n;
    });
    fb_free(e);
    return true;
}

void FbProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    const juce::ScopedTryLock sl(stateLock);
    const int n = buffer.getNumSamples();
    if (!sl.isLocked()) { buffer.clear(); waiting.keep(midi, n, lastEnd); return; }
    sendParams(false);
    fb_offline(engine, isNonRealtime() ? 1 : 0);
    {
        float hb = 0.0f; double ppq = 0.0; bool playing = false;
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition()) {
                if (auto b = pos->getBpm()) hb = (float)*b;
                if (auto q = pos->getPpqPosition()) ppq = *q;
                playing = pos->getIsPlaying();
            }
        leading = beat.load() && playing && wrapperType != wrapperType_Standalone;
        fb_lead(engine, leading ? 1 : 0);
        fb_transport(engine, hb, ppq, playing && (leading || !beat.load()) ? 1 : 0);
        songPpq = ppq;
        beatsASample = hb > 1.0f ? hb / 60.0 / juce::jmax(1.0, getSampleRate()) : 0.0;
        lastEnd = ppq + n * beatsASample;
    }
    if (int r = runRequest.exchange(-1); r >= 0) fb_run(engine, r);
    if (int p = patternRequest.exchange(-1); p >= 0) fb_select_pattern(engine, p);
    if (fillRequest.exchange(0)) fb_fill(engine);
    if (panicRequest.exchange(0)) fb_all_off(engine);
    fb_set_record(engine, recordOn.load());
    {
        auto mm = muteMask.load();
        for (int i = 0; i < FB_NINST; i++) fb_set_mute(engine, i, (int)((mm >> i) & 1u));
    }
    {
        int s1, n1, s2, n2;
        padFifo.prepareToRead(padFifo.getNumReady(), s1, n1, s2, n2);
        for (int k = 0; k < n1; k++) fb_play_hit(engine, padQueue[(size_t)(s1 + k)].first, padQueue[(size_t)(s1 + k)].second, 1);
        for (int k = 0; k < n2; k++) fb_play_hit(engine, padQueue[(size_t)(s2 + k)].first, padQueue[(size_t)(s2 + k)].second, 1);
        padFifo.finishedRead(n1 + n2);
    }

    /* the outs: the main one, and each single out the host has switched on */
    auto mainBus = getBusBuffer(buffer, false, 0);
    float *l = mainBus.getWritePointer(0);
    std::vector<float> tmp;
    float *r = mainBus.getNumChannels() > 1 ? mainBus.getWritePointer(1) : nullptr;
    if (!r) { tmp.resize((size_t)n); r = tmp.data(); }
    float *auxL[FB_NGROUP] = {}, *auxR[FB_NGROUP] = {};
    for (int bus = 1; bus < getBusCount(false); bus++)   /* (the single outs silent unless a group plays there: a DAW
                                                            that sums every out, like Logic, never hears a stray copy) */
        if (getBus(false, bus) != nullptr && getBus(false, bus)->isEnabled()) getBusBuffer(buffer, false, bus).clear();
    /* hosts like Bitwig switch every out on by themselves: the groups leave the main out only when asked (SINGLE OUTS) */
    for (int g = 0; g < FB_NGROUP && singleOuts.load(); g++) {
        if (g + 1 >= getBusCount(false)) break;
        auto *bus = getBus(false, g + 1);
        if (bus == nullptr || !bus->isEnabled()) continue;
        auto ab = getBusBuffer(buffer, false, g + 1);
        if (ab.getNumChannels() < 2) continue;
        auxL[g] = ab.getWritePointer(0);
        auxR[g] = ab.getWritePointer(1);
    }
    /* MIDI at its sample; the hits out as notes (the pads' at the block's start) */
    juce::MidiBuffer out;
    hitsToMidi(out, 0, n);
    waiting.give(beatsASample, [this](const juce::MidiMessage &m, double beats) { beatNow = beats; handleMidi(m); });
    int pos = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) {
            float *al[FB_NGROUP], *ar[FB_NGROUP];
            for (int g = 0; g < FB_NGROUP; g++) { al[g] = auxL[g] ? auxL[g] + pos : nullptr; ar[g] = auxR[g] ? auxR[g] + pos : nullptr; }
            fb_render(engine, l + pos, r + pos, al, ar, at - pos);
            hitsToMidi(out, pos, n);
            pos = at;
        }
        beatNow = songPpq + at * beatsASample;
        handleMidi(meta.getMessage());
    }
    if (pos < n) {
        float *al[FB_NGROUP], *ar[FB_NGROUP];
        for (int g = 0; g < FB_NGROUP; g++) { al[g] = auxL[g] ? auxL[g] + pos : nullptr; ar[g] = auxR[g] ? auxR[g] + pos : nullptr; }
        fb_render(engine, l + pos, r + pos, al, ar, n - pos);
        hitsToMidi(out, pos, n);
    }
    /* the notes' ends (40 ms after each start; one may fall in a later block) */
    for (auto it = noteOffs.begin(); it != noteOffs.end();) {
        if (it->due < sampleClock + n) {
            out.addEvent(juce::MidiMessage::noteOff(10, it->note), (int)juce::jlimit<juce::int64>(0, n - 1, it->due - sampleClock));
            it = noteOffs.erase(it);
        } else ++it;
    }
    sampleClock += n;
    midi.swapWith(out);

    step.store(fb_step(engine));
    pattern.store(fb_pattern(engine));
    nextPattern.store(fb_next_pattern(engine));
    running.store(fb_running(engine));
    fillArmed.store(fb_fill_armed(engine));
    bpm.store(fb_bpm(engine));
    meter.store(fb_meter(engine));
    for (int i = 0; i < FB_NINST; i++) hits[i].store(fb_hits(engine, i));
}

void FbProcessor::hitsToMidi(juce::MidiBuffer &out, int at, int n)
{
    fb_event_t ev[128];
    int k = fb_take_events(engine, ev, 128);
    if (raw[(size_t)P_MIDI_OUT]->load() < 0.5f) return;
    for (int i = 0; i < k; i++) {
        int note = FB_GM_NOTE[ev[i].inst];
        int s = juce::jlimit(0, juce::jmax(0, n - 1), at + ev[i].offset);
        for (auto it = noteOffs.begin(); it != noteOffs.end(); ++it)      /* (the same note still on: end it first) */
            if (it->note == note) { out.addEvent(juce::MidiMessage::noteOff(10, note), s); noteOffs.erase(it); break; }
        out.addEvent(juce::MidiMessage::noteOn(10, note, (juce::uint8)juce::jlimit(1, 127, (int)std::lround(ev[i].velocity * 127.0f))), s);
        noteOffs.push_back({ note, sampleClock + s + (juce::int64)(0.04 * rate) });
    }
}

/* -------------------------------------------------------------------------------- programs --- */
void FbProcessor::beforePattern(int i, const char *what)
{
    history.before("pattern " + juce::String(i), what, [this, i]() -> swtd::History::Restore {
        return [this, i, p = fb_patterns(engine)[i]] { fb_patterns(engine)[i] = p; };
    });
}

void FbProcessor::beforeRecording()
{
    history.close();
    history.before("recording", "RECORDING", [this]() -> swtd::History::Restore {
        return [this, all = std::vector<fb_pattern_t>(fb_patterns(engine), fb_patterns(engine) + FB_NPAT)] { std::copy(all.begin(), all.end(), fb_patterns(engine)); };
    });
    history.close();
}

void FbProcessor::beforeKit()
{
    history.before("kit", "KIT", [this]() -> swtd::History::Restore {
        std::vector<float> v;
        for (auto *p : params) v.push_back(p->getValue());
        return [this, v, k = program] {
            program = k;
            for (int i = 0; i < FB_NPARAM; i++) {
                auto *p = params[(size_t)i];
                if (fb_kit_keeps(i) || p->getValue() == v[(size_t)i]) continue;
                swtd::gestureBegin(p); p->setValueNotifyingHost(v[(size_t)i]); swtd::gestureEnd(p);
            }
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
        };
    });
}

void FbProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    if (juce::MessageManager::existsAndIsCurrentThread()) beforeKit();
    program = index;
    std::vector<float> v((size_t)FB_NPARAM);
    if (index < FB_NKITS) fb_kit_values(index, v.data());
    else v = userKits[(size_t)(index - FB_NKITS)].v;
    for (int i = 0; i < FB_NPARAM; i++) {
        if (fb_kit_keeps(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String FbProcessor::getProgramName(int index)
{
    if (index >= 0 && index < FB_NKITS) return FB_KITS[index].name;
    if (index >= FB_NKITS && index < getNumPrograms()) return userKits[(size_t)(index - FB_NKITS)].name;
    return {};
}

void FbProcessor::loadUserKits()
{
    userKits.clear();
    auto files = userFolder().getChildFile("Kits").findChildFiles(juce::File::findFiles, false, "*.fbk");
    files.sort();
    float def[FB_NPARAM];
    fb_kit_values(0, def);
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("FBKIT")) continue;
            UserKit u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)FB_NPARAM);
            for (int i = 0; i < FB_NPARAM; i++) {
                float lo = fb_param_info(i)->kind == PK_BIPOLAR ? -1.0f : 0.0f;
                u.v[(size_t)i] = juce::jlimit(lo, fb_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[i]));
            }
            userKits.push_back(std::move(u));
        }
}

int FbProcessor::saveKit(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 16);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("FBKIT");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < FB_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)value(i));
    auto folder = userFolder().getChildFile("Kits");
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".fbk"))) return -1;
    loadUserKits();
    for (size_t i = 0; i < userKits.size(); i++)
        if (userKits[i].name == clean) {
            program = FB_NKITS + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void FbProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("uiScale", (double)uiScale.load());
    xml->setAttribute("pattern", pattern.load());
    xml->setAttribute("mode", beat.load() ? "BEAT" : "DAWLESS");
    xml->setAttribute("selected", selected.load());
    xml->setAttribute("bank", bank.load());
    xml->setAttribute("partB", partB.load());
    xml->setAttribute("mutes", (int)muteMask.load());
    xml->setAttribute("singleOuts", singleOuts.load());
    xml->setAttribute("hostUses", (int)hostUses.load());
    {
        const juce::ScopedLock sl(stateLock);
        xml->setAttribute("patterns", juce::Base64::toBase64(fb_patterns(engine), sizeof(fb_pattern_t) * FB_NPAT));
    }
    {                                            /* SWTD Link: D4WN reads the voices and their knobs from here */
        static const char *const words[] = {"bd1 bd","bd2 bd","sd","rs","cy","oh","hh","cl","cp","ltc tt","mtc tt","htc tt","cb","ma"};
        std::vector<swtd::link::Voice> vs;
        for (int i = 0; i < FB_NINST; ++i) {
            swtd::link::Voice v;
            v.name = FB_INST_NAME[i];
            v.note = FB_GM_NOTE[i];
            v.params = swtd::link::knobs(*this, juce::StringArray::fromTokens(words[i], " ", ""));
            vs.push_back(v);
        }
        swtd::link::write(*xml, vs, "mode", "BEAT");
        writeLink(*xml);
    }
    copyXmlToBinary(*xml, dest);
}

void FbProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    beat.store(xml->getStringAttribute("mode") == "BEAT");
    xml->removeAttribute("mode");
    if (juce::MessageManager::existsAndIsCurrentThread()) history.clear();
    program = juce::jlimit(0, getNumPrograms() - 1, xml->getIntAttribute("program", 0));
    {
        double v = xml->getDoubleAttribute("uiScale", (double)lastScale());
        uiScale.store(v > 0.0 ? (float)juce::jlimit(0.35, 1.5, v) : -1.0f);   /* (-1: never set) */
    }
    selected.store(juce::jlimit(0, FB_NINST - 1, xml->getIntAttribute("selected", 0)));
    bank.store(juce::jlimit(0, 3, xml->getIntAttribute("bank", 0)));
    partB.store(xml->getIntAttribute("partB", 0) ? 1 : 0);
    muteMask.store((juce::uint32)xml->getIntAttribute("mutes", 0));
    singleOuts.store(xml->getIntAttribute("singleOuts", 0) ? 1 : 0);
    hostUses.store(xml->hasAttribute("hostUses") ? (juce::uint32)xml->getIntAttribute("hostUses") : beat.load() ? 0xffffu : 0u);   /* (a song from before: all are the host's) */
    xml->removeAttribute("hostUses");
    juce::MemoryOutputStream blob;
    if (juce::Base64::convertFromBase64(blob, xml->getStringAttribute("patterns")) && blob.getDataSize() == sizeof(fb_pattern_t) * FB_NPAT) {
        const juce::ScopedLock sl(stateLock);
        std::memcpy(fb_patterns(engine), blob.getData(), blob.getDataSize());
        auto *p = fb_patterns(engine);
        for (int i = 0; i < FB_NPAT; i++) p[i].len = (juce::uint8)juce::jlimit(1, FB_STEPS, (int)p[i].len);
    }
    {
        const juce::ScopedLock sl(stateLock);
        int pt = juce::jlimit(0, FB_NPAT - 1, xml->getIntAttribute("pattern", 0));
        fb_select_pattern(engine, pt);
        pattern.store(pt);
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<fb_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *FbProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new FbEditor(*this); }

/* ---------------------------------------------------------------------------------------- the stems --- */
swtd::stems::Job FbProcessor::stemJob()
{
    double tempo = bpm.load();
    if (tempo < 20.0 || tempo > 400.0) tempo = fb_tempo_bpm(value(P_TEMPO));
    const int pat = juce::jlimit(0, FB_NPAT - 1, pattern.load());
    swtd::stems::Job j;
    j.product = "MF FRANZBAER";
    j.bpm = tempo;
    {
        const juce::ScopedLock sl(stateLock);
        j.beats = juce::jlimit(1, FB_STEPS, (int)fb_patterns(engine)[pat].len) * 0.25;
    }
    j.name = "Pattern " + juce::String::charToString((juce::juce_wchar)('A' + pat / 16)) + juce::String(pat % 16 + 1).paddedLeft('0', 2);
    return j;
}

void FbProcessor::stemSetup(juce::AudioProcessor &copy, bool split)
{
    auto &c = static_cast<FbProcessor &>(copy);
    c.beat = false;
    c.singleOuts = split ? 1 : 0;
    c.muteMask = muteMask.load();
    c.patternRequest = pattern.load();
    if (auto *p = c.params[(size_t)P_SEQ_MODE]) p->setValueNotifyingHost(p->convertTo0to1((float)SM_DAW));
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new FbProcessor(); }
