/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "BinaryData.h"
#include "Art.h"
#include <cmath>
#include <cstring>
#include "../common/SwtdPicture.h"

using namespace fb_ui;
using juce::Colour;
using P2 = juce::Point<float>;

namespace {
constexpr float PI = 3.14159265f;
const Colour INK(0xff141414), INK_EDIT(0xffe9e7e0), RED(0xffff2a1c);
constexpr float ART = 2.0f;                 /* the materials' pixels per unit */

/* the layout is measured on the hardware's photo (1280 px wide: the face from x 118 to 1162, y 395 to 905) and
   scaled onto the panel: the face 1656 wide from x 110, y 48 */
constexpr float S = 1656.0f / 1044.0f;
inline float PX(float x) { return (float)Panel::CHEEK + (x - 118.0f) * S; }
inline float PY(float y) { return 48.0f + (y - 395.0f) * S; }
inline P2 PP(float x, float y) { return { PX(x), PY(y) }; }

constexpr float FACE_X = (float)Panel::CHEEK, FACE_Y = 48.0f, FACE_W = 1656.0f, FACE_H = 809.0f;
constexpr float EDIT_Y = (float)Panel::HW_H;

/* the 16 step buttons: evenly from the first to the last */
inline float stepX(int i) { return 230.0f + (float)i * (1048.0f - 230.0f) / 15.0f; }
const float INST_X[15] = { 230, 293, 350, 410, 470, 532, 597, 660, 720, 785, 850, 917, 982, 1048, 1113 };

/* a 5 x 7 dot-matrix character set (the display) */
struct Glyph { char c; juce::uint8 rows[7]; };
const Glyph GLYPHS[] = {
    { '0', { 14, 17, 19, 21, 25, 17, 14 } }, { '1', { 4, 12, 4, 4, 4, 4, 14 } }, { '2', { 14, 17, 1, 2, 4, 8, 31 } },
    { '3', { 31, 2, 4, 2, 1, 17, 14 } }, { '4', { 2, 6, 10, 18, 31, 2, 2 } }, { '5', { 31, 16, 30, 1, 1, 17, 14 } },
    { '6', { 6, 8, 16, 30, 17, 17, 14 } }, { '7', { 31, 1, 2, 4, 8, 8, 8 } }, { '8', { 14, 17, 17, 14, 17, 17, 14 } },
    { '9', { 14, 17, 17, 15, 1, 2, 12 } }, { 'A', { 14, 17, 17, 31, 17, 17, 17 } }, { 'B', { 30, 17, 17, 30, 17, 17, 30 } },
    { 'C', { 14, 17, 16, 16, 16, 17, 14 } }, { 'D', { 28, 18, 17, 17, 17, 18, 28 } }, { 'E', { 31, 16, 16, 30, 16, 16, 31 } },
    { 'F', { 31, 16, 16, 30, 16, 16, 16 } }, { 'G', { 14, 17, 16, 23, 17, 17, 15 } }, { 'H', { 17, 17, 17, 31, 17, 17, 17 } },
    { 'I', { 14, 4, 4, 4, 4, 4, 14 } }, { 'J', { 7, 2, 2, 2, 2, 18, 12 } }, { 'K', { 17, 18, 20, 24, 20, 18, 17 } },
    { 'L', { 16, 16, 16, 16, 16, 16, 31 } }, { 'M', { 17, 27, 21, 21, 17, 17, 17 } }, { 'N', { 17, 17, 25, 21, 19, 17, 17 } },
    { 'O', { 14, 17, 17, 17, 17, 17, 14 } }, { 'P', { 30, 17, 17, 30, 16, 16, 16 } }, { 'Q', { 14, 17, 17, 17, 21, 18, 13 } },
    { 'R', { 30, 17, 17, 30, 20, 18, 17 } }, { 'S', { 15, 16, 16, 14, 1, 1, 30 } }, { 'T', { 31, 4, 4, 4, 4, 4, 4 } },
    { 'U', { 17, 17, 17, 17, 17, 17, 14 } }, { 'V', { 17, 17, 17, 17, 17, 10, 4 } }, { 'W', { 17, 17, 17, 21, 21, 21, 10 } },
    { 'X', { 17, 17, 10, 4, 10, 17, 17 } }, { 'Y', { 17, 17, 17, 10, 4, 4, 4 } }, { 'Z', { 31, 1, 2, 4, 8, 16, 31 } },
    { '-', { 0, 0, 0, 31, 0, 0, 0 } }, { '.', { 0, 0, 0, 0, 0, 12, 12 } }, { ':', { 0, 12, 12, 0, 12, 12, 0 } },
    { '/', { 0, 1, 2, 4, 8, 16, 0 } }, { '%', { 24, 25, 2, 4, 8, 19, 3 } }, { '+', { 0, 4, 4, 31, 4, 4, 0 } },
    { '#', { 10, 10, 31, 10, 31, 10, 10 } }, { '>', { 8, 4, 2, 1, 2, 4, 8 } }, { '<', { 2, 4, 8, 16, 8, 4, 2 } },
    { '!', { 4, 4, 4, 4, 4, 0, 4 } }, { '?', { 14, 17, 1, 2, 4, 0, 4 } }, { '\'', { 12, 4, 8, 0, 0, 0, 0 } },
    { '(', { 2, 4, 8, 8, 8, 4, 2 } }, { ')', { 8, 4, 2, 2, 2, 4, 8 } }, { '*', { 0, 4, 21, 14, 21, 4, 0 } },
    { '=', { 0, 0, 31, 0, 31, 0, 0 } }, { '_', { 0, 0, 0, 0, 0, 0, 31 } }, { '\x01', { 10, 0, 14, 17, 31, 17, 17 } },
    { '\x02', { 4, 6, 7, 7, 7, 6, 4 } },
};
const juce::uint8 *glyph(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 32);
    for (auto &g : GLYPHS) if (g.c == c) return g.rows;
    return nullptr;
}
} // namespace

/* ------------------------------------------------------------------------------------ fonts --- */
static Fonts *fonts = nullptr;
Fonts &Fonts::get()
{
    if (fonts == nullptr) {
        fonts = new Fonts();
        fonts->regular = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansMono_ttf, BinaryData::DejaVuSansMono_ttfSize);
        fonts->bold = juce::Typeface::createSystemTypefaceFor(BinaryData::DejaVuSansMonoBold_ttf, BinaryData::DejaVuSansMonoBold_ttfSize);
    }
    return *fonts;
}
void Fonts::release() { delete fonts; fonts = nullptr; }
void releaseBackground();
UiResources::~UiResources() { Fonts::release(); fb_art::releaseCaches(); releaseBackground(); }
juce::Font Fonts::label(float h) const { return juce::Font(juce::FontOptions(regular).withHeight(h)); }
juce::Font Fonts::heavy(float h) const { return juce::Font(juce::FontOptions(bold).withHeight(h)); }

/* ---------------------------------------------------------------------------------- control --- */
Control::Control(Panel &p, int pr) : panel(p), param(pr) {}
float Control::value() const { return panel.proc.value(param); }
float Control::lo() const { return fb_param_info(param)->kind == PK_BIPOLAR ? -1.0f : 0.0f; }
float Control::hi() const { return fb_param_max(param); }
void Control::setValue(float v)
{
    auto *p = panel.proc.param(param);
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(lo(), hi(), v)));
    panel.touched(param);
}
bool Control::hostMenu(const juce::MouseEvent &e)
{
    menuClick = e.mods.isPopupMenu();
    if (!menuClick) return false;
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        if (auto *host = ed->getHostContext())
            if (auto menu = host->getContextMenuForParameter(panel.proc.param(param)))
                menu->showNativeMenu(ed->getMouseXYRelative());
    return true;
}
void Control::begin() { swtd::gestureBegin(panel.proc.param(param)); panel.touched(param); }
void Control::end() { swtd::gestureEnd(panel.proc.param(param)); }
bool Control::changed()
{
    float v = value();
    if (v == drawn) return false;
    drawn = v;
    return true;
}

/* ------------------------------------------------------------------------------------- knob --- */
Knob::Knob(Panel &p, int pr, Kind k, juce::uint32 v) : Control(p, pr), kind(k), variant(v) {}
float Knob::diameter() const { return kind == MAIN ? 56.0f : kind == DATA ? 68.0f : kind == SMALL ? 42.0f : 30.0f; }

void Knob::paint(juce::Graphics &g)
{
    float d = diameter();
    auto c = getBounds().toFloat().getCentre();
    auto imgs = fb_art::knob(d, c, variant, ART);
    float size = imgs.size;
    juce::Rectangle<float> r(((float)getWidth() - size) * 0.5f, ((float)getHeight() - size) * 0.5f, size, size);
    g.setOpacity(1.0f); g.drawImage(imgs.body, r, juce::RectanglePlacement::stretchToFit);
    /* the pointer: a white line painted across the top and over its edge; not every one as fresh */
    float norm = (value() - lo()) / std::max(0.001f, hi() - lo());
    float a = -0.75f * PI + 1.5f * PI * norm, R = d * 0.5f, cx = r.getCentreX(), cy = r.getCentreY();
    float sx = std::sin(a), sy = -std::cos(a);
    float wear = (float)((variant >> 7) & 255) / 255.0f;
    float w = d * 0.075f;
    g.setColour(Colour(0x60000000));
    g.drawLine(cx + sx * R * 0.16f, cy + sy * R * 0.16f + 0.5f, cx + sx * R * 0.8f, cy + sy * R * 0.8f + 0.5f, w + 0.8f);
    Colour paint = Colour(0xfff6f5f0).interpolatedWith(Colour(0xffe4ddcc), wear * 0.7f);
    juce::Path ptr;
    ptr.startNewSubPath(cx + sx * R * 0.16f, cy + sy * R * 0.16f);
    ptr.lineTo(cx + sx * R * 0.71f, cy + sy * R * 0.71f);
    g.setColour(paint.withAlpha(0.94f));
    g.strokePath(ptr, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    /* over the fillet the paint is darker (it faces away) and thinner where fingers rub */
    g.setColour(paint.withMultipliedBrightness(0.62f).withAlpha(0.85f - 0.4f * wear));
    g.drawLine(cx + sx * R * 0.71f, cy + sy * R * 0.71f, cx + sx * R * 0.8f, cy + sy * R * 0.8f, w * 0.9f);
    if (wear > 0.55f) {                                         /* (a chip in the paint) */
        g.setColour(Colour(0xff161616));
        float t = 0.4f + 0.25f * wear;
        g.fillEllipse(cx + sx * R * t - w * 0.3f, cy + sy * R * t - w * 0.3f, w * 0.6f, w * 0.6f);
    }
    g.setOpacity(1.0f); g.drawImage(imgs.gloss, r, juce::RectanglePlacement::stretchToFit);
}

void Knob::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void Knob::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float range = hi() - lo();
    float sens = e.mods.isShiftDown() ? 900.0f : 220.0f;
    if (fb_param_info(param)->kind == PK_CHOICE) sens = 36.0f * range;
    setValue(startV - (float)e.getDistanceFromDragStartY() / sens * range);
}
void Knob::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void Knob::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param);
    begin(); p->setValueNotifyingHost(p->getDefaultValue()); end();
}
void Knob::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    begin(); setValue(value() + w.deltaY * 0.05f * (hi() - lo())); end();
}

/* ------------------------------------------------------------------------------------ fader --- */
void Fader::paint(juce::Graphics &g)
{
    float v = (value() - lo()) / std::max(0.001f, hi() - lo());
    float cy = 15.0f + (1.0f - v) * TRAVEL;
    auto img = fb_art::faderCap(getBounds().toFloat().getCentre(), variant, ART);
    g.setOpacity(1.0f); g.drawImage(img, juce::Rectangle<float>((float)getWidth() * 0.5f - 22.0f, cy - 15.0f, 44.0f, 34.0f), juce::RectanglePlacement::stretchToFit);
}
void Fader::mouseDown(const juce::MouseEvent &e) { if (hostMenu(e)) return; startV = value(); begin(); }
void Fader::mouseDrag(const juce::MouseEvent &e)
{
    if (menuClick || e.mods.isPopupMenu()) return;
    float sens = e.mods.isShiftDown() ? TRAVEL * 4.0f : TRAVEL;
    setValue(startV - (float)e.getDistanceFromDragStartY() / sens * (hi() - lo()));
}
void Fader::mouseUp(const juce::MouseEvent &) { if (!menuClick) end(); menuClick = false; }
void Fader::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param);
    begin(); p->setValueNotifyingHost(p->getDefaultValue()); end();
}
void Fader::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { begin(); setValue(value() + w.deltaY * 0.04f); end(); }

/* --------------------------------------------------------------------------------- LED switch --- */
void LedSwitch::paint(juce::Graphics &g)
{
    fb_art::led(g, getLocalBounds().toFloat().getCentre(), 3.8f, value() > 0.5f ? 1.0f : 0.0f, RED);
}
void LedSwitch::mouseDown(const juce::MouseEvent &e)
{
    if (hostMenu(e)) return;
    begin(); setValue(value() > 0.5f ? 0.0f : 1.0f); end();
    repaint();
}

/* --------------------------------------------------------------------------------- HwButton --- */
HwButton::HwButton(Panel &p, float d, P2 lo, bool led, juce::uint32 v) : panel(p), capD(d), ledOff(lo), hasLed(led), variant(v) {}
P2 HwButton::capCentre() const
{
    /* the cap's centre in the component: the bounds were made around the cap and the LED */
    float minX = hasLed ? std::min(0.0f, ledOff.x) : 0.0f, minY = hasLed ? std::min(0.0f, ledOff.y) : 0.0f;
    return { capD * 0.5f + 10.0f - minX, capD * 0.5f + 10.0f - minY };
}
void HwButton::paint(juce::Graphics &g)
{
    auto c = capCentre();
    float size = capD + 18.0f;
    auto img = fb_art::buttonCap(capD, getPosition().toFloat() + c, variant, ART);
    auto r = juce::Rectangle<float>(c.x - size * 0.5f, c.y - size * 0.5f + (down ? 0.7f : 0.0f), size, size);
    g.setOpacity(1.0f); g.drawImage(img, r, juce::RectanglePlacement::stretchToFit);
    if (down) { g.setColour(Colour(0x30000000)); g.fillEllipse(c.x - capD * 0.5f, c.y - capD * 0.5f + 0.7f, capD, capD); }
    if (hasLed) fb_art::led(g, c + ledOff, 3.8f, shown < 0 ? 0.0f : shown, RED);
}
void HwButton::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    down = true; repaint();
    if (onPress) onPress(e);
}
void HwButton::mouseUp(const juce::MouseEvent &) { down = false; repaint(); }

/* ---------------------------------------------------------------------------------- display --- */
void Display::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat();
    /* the window: a black bezel, red-tinted glass */
    g.setColour(Colour(0x60ffffff)); g.fillRoundedRectangle(r.translated(0, 1.0f), 4.0f);
    g.setColour(Colour(0xff020202)); g.fillRoundedRectangle(r, 4.0f);
    auto in = r.reduced(5.0f);
    juce::ColourGradient gl(Colour(0xff160404), in.getX(), in.getY(), Colour(0xff0a0101), in.getRight(), in.getBottom(), false);
    g.setGradientFill(gl); g.fillRoundedRectangle(in, 2.5f);
    const int cols = 20, rows = 2;
    float pitch = std::min((in.getWidth() - 8.0f) / (float)(cols * 6 - 1), (in.getHeight() - 8.0f) / (float)(rows * 8 - 1));
    float ox = in.getX() + (in.getWidth() - pitch * (float)(cols * 6 - 1)) * 0.5f;
    float oy = in.getY() + (in.getHeight() - pitch * (float)(rows * 8 - 1)) * 0.5f;
    float dot = pitch * 0.78f;
    for (int line = 0; line < rows; line++) {
        auto text = (line == 0 ? line1 : line2).toUpperCase();
        text = text.replace(juce::String::fromUTF8("\xc3\x84"), "\x01");
        for (int ch = 0; ch < cols; ch++) {
            char c = ch < text.length() ? (char)text[ch] : ' ';
            auto *gl7 = glyph(c);
            for (int y = 0; y < 7; y++)
                for (int x = 0; x < 5; x++) {
                    bool on = gl7 && ((gl7[y] >> (4 - x)) & 1);
                    float px = ox + pitch * (float)(ch * 6 + x), py = oy + pitch * (float)(line * 8 + y);
                    if (on) {
                        g.setColour(RED.withAlpha(0.18f)); g.fillEllipse(px - dot * 0.5f, py - dot * 0.5f, dot * 2.0f, dot * 2.0f);
                        g.setColour(Colour(0xffff4a36)); g.fillEllipse(px, py, dot, dot);
                    } else {
                        g.setColour(Colour(0xff2c0806)); g.fillEllipse(px, py, dot, dot);
                    }
                }
        }
    }
    /* the glass's reflection */
    juce::Path refl;
    refl.startNewSubPath(in.getX(), in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.55f, in.getY());
    refl.lineTo(in.getX() + in.getWidth() * 0.35f, in.getBottom());
    refl.lineTo(in.getX(), in.getBottom());
    refl.closeSubPath();
    g.setColour(Colour(0x0cffffff)); g.fillPath(refl);
    g.setColour(Colour(0x24ffffff)); g.drawHorizontalLine((int)in.getY() + 1, in.getX() + 4, in.getRight() - 4);
}

/* ------------------------------------------------------------------------------------ meter --- */
void Meter::paint(juce::Graphics &g)
{
    const int n = 10;
    float db = 20.0f * std::log10(std::max(1e-5f, shown));
    float h = (float)getHeight() / (float)n;
    for (int i = 0; i < n; i++) {
        float thr = -30.0f + 3.3f * (float)i;
        float on = db >= thr ? 1.0f : 0.0f;
        fb_art::led(g, { (float)getWidth() * 0.5f, (float)getHeight() - h * ((float)i + 0.5f) }, 3.2f, on * (i >= 8 ? 1.0f : 0.8f), RED);
    }
}

/* ------------------------------------------------------------------------------------ panel --- */
Panel::Panel(FbProcessor &p) : proc(p)
{
    setSize(W, H);
    for (int i = 0; i < FB_NINST; i++) lastHits[i] = proc.hits[i].load();
    build();
    phone = proc.remote.makeButton(juce::Colour(0xffe2e4e6), juce::Colour(0xff2c2e31));
    /* four keys, two by two, in the middle between the name and the frame */
    phone->setBounds(1533, 114, 92, 32);
    addAndMakeVisible(*phone);
    outsKey.setBounds(1633, 114, 92, 32);
    outsKey.on = proc.singleOuts.load() != 0;
    outsKey.setTooltip("OUTS: lamp off = every drum on the main out. Lamp on = each drum on its own out, to record or export it alone "
                       "(switch the plugin's outputs on in your DAW first)");
    addAndMakeVisible(outsKey);
    /* WAV / MIDI under PHONE: pressed they render the pattern, dragged it goes into the DAW (swtd-drag/) */
    auto make = [this](swtd::drag::Take &t) { return proc.dragTake(t); };
    dragWav = std::make_unique<swtd::drag::Key>(swtd::drag::Key::WAV, "MF FRANZBAER", make);
    dragMidi = std::make_unique<swtd::drag::Key>(swtd::drag::Key::MIDI, "MF FRANZBAER", make);
    for (auto *k : { dragWav.get(), dragMidi.get() }) {
        k->body = juce::Colour(0xff3a3c40);
        k->text = juce::Colour(0xffe2e4e6);
        k->lit = juce::Colour(0xffff3b30);
        k->fontFn = [](float h) { return Fonts::get().heavy(h); };
        addAndMakeVisible(*k);
    }
    dragWav->setBounds(1533, 154, 59, 28);
    dragMidi->setBounds(1599, 154, 60, 28);
    /* STEMS: every drum as its own WAV (common/SwtdStems.h) */
    stems.body = dragWav->body;
    stems.text = dragWav->text;
    stems.lit = dragWav->lit;
    stems.fontFn = dragWav->fontFn;
    stems.setBounds(1666, 154, 59, 28);
    addAndMakeVisible(stems);
    startTimerHz(30);
}

/* the same key as PHONE beside it, its lamp in the panel's red */
void Panel::OutsKey::paint(juce::Graphics &g)
{
    auto r = getLocalBounds().toFloat().reduced(1.5f, 2.0f).withTrimmedBottom(0.5f);
    const float rad = 3.5f;
    g.setColour(juce::Colours::black.withAlpha(0.45f));
    g.fillRoundedRectangle(r.translated(0.0f, 1.6f).expanded(0.6f), rad + 0.6f);
    if (down) r = r.translated(0.0f, 0.8f);
    const auto face = juce::Colour(0xff2c2e31).brighter(hover ? 0.10f : 0.0f);
    g.setGradientFill(juce::ColourGradient(face.brighter(down ? 0.05f : 0.18f), r.getX(), r.getY(), face.darker(0.35f), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, rad);
    g.setColour(juce::Colours::white.withAlpha(0.10f));
    g.drawLine(r.getX() + rad, r.getY() + 0.8f, r.getRight() - rad, r.getY() + 0.8f, 1.0f);
    g.setColour(juce::Colours::black.withAlpha(0.55f));
    g.drawRoundedRectangle(r, rad, 1.0f);
    const float d = 7.0f;
    auto led = juce::Rectangle<float>(d, d).withCentre({ r.getX() + r.getHeight() * 0.5f + 1.0f, r.getCentreY() });
    if (on) {
        g.setGradientFill(juce::ColourGradient(RED.withAlpha(0.5f), led.getCentreX(), led.getCentreY(), RED.withAlpha(0.0f), led.getCentreX() + d * 1.6f, led.getCentreY(), true));
        g.fillEllipse(led.expanded(d * 1.1f));
    }
    g.setColour(on ? RED : juce::Colour(0xff050505));
    g.fillEllipse(led);
    g.setColour(juce::Colours::white.withAlpha(on ? 0.6f : 0.08f));
    g.fillEllipse(led.reduced(d * 0.3f).translated(-d * 0.12f, -d * 0.12f));
    g.setColour(juce::Colour(0xffe2e4e6).withAlpha(hover ? 1.0f : 0.88f));
    g.setFont(juce::Font(juce::FontOptions(13.75f, juce::Font::bold).withKerningFactor(0.08f)));
    g.drawFittedText("OUTS", r.withTrimmedLeft(r.getHeight() * 0.8f + 2.0f).withTrimmedRight(3).toNearestInt(), juce::Justification::centred, 1, 0.7f);
}

void Panel::OutsKey::mouseUp(const juce::MouseEvent &e)
{
    if (down && getLocalBounds().contains(e.getPosition())) p.toggleOuts();
    down = false;
    repaint();
}

/* the outs: all on the main one, or the single outs (the OUTS key and SHIFT + CB) */
void Panel::toggleOuts()
{
    const int on = proc.singleOuts.load() ? 0 : 1;
    proc.singleOuts.store(on);
    outsKey.on = on != 0;
    outsKey.repaint();
    message(on ? "OUTS: SINGLE" : "OUTS: ALL ON MAIN");
}

std::function<juce::uint32()> Panel::clock;
void Panel::touched(int i) { lastTouched = i; touchedAt = Panel::now(); }
void Panel::message(const juce::String &m) { msg = m; messageAt = Panel::now(); }

Knob *Panel::knob(int param, Knob::Kind k, P2 c, const char *label, const char *label2)
{
    juce::uint32 v = (juce::uint32)(param * 2654435761u) ^ 0x5EEDu;
    auto *kn = new Knob(*this, param, k, v);
    owned.emplace_back(kn); controls.push_back(kn); addAndMakeVisible(kn);
    float s = kn->diameter() + 34.0f;
    kn->setBounds(juce::Rectangle<float>(c.x - s * 0.5f, c.y - s * 0.5f, s, s).toNearestInt());
    float d = kn->diameter();
    if (k == Knob::MAIN || k == Knob::DATA) {
        scales.push_back({ c, d * 0.5f + 8.0f, k == Knob::DATA ? 1 : 0, k == Knob::DATA });
        if (label) prints.push_back({ label, { c.x - 60, c.y + d * 0.5f + 21.0f, 120, 17 }, 15.0f, false, juce::Justification::centred });
    } else {
        scales.push_back({ c, d * 0.5f + 6.0f, -1, k == Knob::PAN });
        if (label) prints.push_back({ label, { c.x - 50, c.y + d * 0.5f + 11, 100, 14 }, 12.0f, false, juce::Justification::centred });
    }
    if (label2) prints.push_back({ label2, { c.x - 60, c.y + d * 0.5f + 38.0f, 120, 17 }, 15.0f, false, juce::Justification::centred });
    hot.push_back(c);
    return kn;
}

HwButton *Panel::button(P2 c, float d, P2 ledOff, bool hasLed)
{
    auto *b = new HwButton(*this, d, ledOff, hasLed, (juce::uint32)(c.x * 131.0f + c.y * 17.0f));
    owned.emplace_back(b); buttons.push_back(b); addAndMakeVisible(b);
    float minX = std::min(0.0f, ledOff.x), minY = std::min(0.0f, ledOff.y);
    float maxX = std::max(0.0f, ledOff.x), maxY = std::max(0.0f, ledOff.y);
    float w = d + 20.0f + (hasLed ? maxX - minX : 0.0f), h = d + 20.0f + (hasLed ? maxY - minY : 0.0f);
    if (!hasLed) minX = minY = 0;
    b->setBounds(juce::Rectangle<float>(c.x - d * 0.5f - 10.0f + minX, c.y - d * 0.5f - 10.0f + minY, w, h).toNearestInt());
    hot.push_back(c);
    return b;
}

void Panel::build()
{
    auto print = [&](const juce::String &t, P2 c, float h = 12.5f, bool bold = false, float w = 140.0f) {
        prints.push_back({ t, { c.x - w * 0.5f, c.y - h * 0.5f, w, h + 2.0f }, h, bold, juce::Justification::centred });
    };
    /* ------------------------------------------------------ the rear sockets' names --- */
    const float rearX[12] = { 228, 318, 403, 467, 532, 650, 723, 806, 876, 952, 1025, 1135 };
    const char *rearN[12] = { "POWER", "ON/OFF", "MIDI In1", "MIDI In2", "MIDI Out", "BD Out", "SD/RS Out", "HH/CY Out",
                              "CP Out", "TO/CO Out", "CB/CL Out", "Audio Out" };
    for (int i = 0; i < 12; i++) print(rearN[i], PP(rearX[i], 411), 12.0f);
    /* ------------------------------------------------------------- the CV jacks --- */
    const char *jn[7] = { "CV1", "CV2", "CV3", "Gate1", "Gate2", "Start", "Sync" };
    for (int i = 0; i < 7; i++) {
        jacks.push_back(PP(INST_X[i], 452));
        print(jn[i], PP(INST_X[i], 480), 12.5f);
    }
    /* ------------------------------------------------------- the instrument row --- */
    const char *in[15] = { "BD1", "BD2", "SD", "RS", "CY", "OH", "HH", "CL", "CP", "LTC", "MTC", "HTC", "CB", "MA", "Master" };
    for (int i = 0; i < 15; i++) {
        auto *b = button(PP(INST_X[i], 504), 24.0f, { -26.0f, 0.0f }, true);
        print(in[i], PP(INST_X[i], 525), 12.5f);
        if (i < FB_NINST) {
            b->onPress = [this, i](const juce::MouseEvent &) { instPressed(i); };
            b->ledLevel = [this, i] {
                auto now = Panel::now();
                float flash = now - flashAt[i] < 90 ? 0.45f : 0.0f;
                if (mode == MUTE) return ((proc.muteMask.load() >> i) & 1u) ? flash * 0.5f : 1.0f;
                return proc.selected.load() == i ? 1.0f : flash;
            };
        } else {
            b->onPress = [this](const juce::MouseEvent &) { setMode(mode == MUTE ? STEP : MUTE); message(mode == MUTE ? "MUTE: INSTRUMENTS" : ""); };
            b->ledLevel = [this] { return mode == MUTE ? 1.0f : 0.0f; };
        }
    }
    /* --------------------------------------------------------------- the knobs --- */
    using K = Knob::Kind;
    const float R1 = 575, R2 = 660, R3 = 745;
    knob(P_BD1_ATTACK, K::MAIN, PP(236, R1), "Attack");  knob(P_BD1_DECAY, K::MAIN, PP(318, R1), "Decay");
    knob(P_BD1_PITCH, K::MAIN, PP(236, R2), "Pitch");    knob(P_BD1_TUNE, K::MAIN, PP(318, R2), "Tune");
    knob(P_BD1_NOISE, K::MAIN, PP(236, R3), "Noise");    knob(P_BD1_FILTER, K::MAIN, PP(318, R3), "Filter");
    knob(P_BD2_DECAY, K::MAIN, PP(404, R1), "Decay");    knob(P_BD2_TUNE, K::MAIN, PP(404, R2), "Tune");
    knob(P_BD2_TONE, K::MAIN, PP(404, R3), "Tone");
    knob(P_SD_TUNE, K::MAIN, PP(486, R1), "Tune");       knob(P_SD_DTUNE, K::MAIN, PP(565, R1), "D-Tune");
    knob(P_SD_SNAPPY, K::MAIN, PP(486, R2), "Snappy");   knob(P_SD_SDECAY, K::MAIN, PP(565, R2), "S.Decay");
    knob(P_SD_TONE, K::MAIN, PP(486, R3), "Tone");       knob(P_SD_DECAY, K::MAIN, PP(565, R3), "Decay");
    knob(P_CY_DECAY, K::MAIN, PP(651, R1), "Decay");     knob(P_CY_TONE, K::MAIN, PP(651, R2), "Tone");
    knob(P_OH_DECAY, K::MAIN, PP(730, R1), "Decay");     knob(P_HH_DECAY, K::MAIN, PP(730, R2), "Decay");
    knob(P_CL_TUNE, K::MAIN, PP(651, R3), "Tune");       knob(P_CL_DECAY, K::MAIN, PP(730, R3), "Decay");
    knob(P_CP_DECAY, K::MAIN, PP(812, R1), "Decay");     knob(P_CP_FILTER, K::MAIN, PP(812, R2), "Filter");
    knob(P_CP_ATTACK, K::MAIN, PP(812, R3), "Attack");
    const int tt[3] = { P_HTC_TUNE, P_MTC_TUNE, P_LTC_TUNE }, tc[3] = { P_HTC_CONGA, P_MTC_CONGA, P_LTC_CONGA };
    const float tr[3] = { R1, R2, R3 };
    for (int t = 0; t < 3; t++) {
        knob(tt[t], K::MAIN, PP(893, tr[t]), "Tune");
        knob(tt[t] + 1, K::MAIN, PP(990, tr[t]), "Decay");
        auto *ls = new LedSwitch(*this, tc[t]);
        owned.emplace_back(ls); controls.push_back(ls); addAndMakeVisible(ls);
        auto c = PP(941.5f, tr[t] + 8.0f);
        ls->setBounds(juce::Rectangle<float>(c.x - 12, c.y - 12, 24, 24).toNearestInt());
        print("Tom", PP(941.5f, tr[t] - 6.0f), 12.0f);
    }
    knob(P_TEMPO, K::DATA, PP(1100, R1), nullptr);
    prints.push_back({ "Data", { PX(1100) - 60, PY(R1) + 52, 120, 17 }, 15.0f, false, juce::Justification::centred });
    prints.push_back({ "Tempo", { PX(1100) - 60, PY(R1) + 73, 120, 17 }, 15.0f, false, juce::Justification::centred });

    /* the boxes (the print's frames; also the section zoom's sections) */
    auto box = [&](const char *n, float x0, float y0, float x1, float y1) {
        juce::Rectangle<float> a(PX(x0), PY(y0), PX(x1) - PX(x0), PY(y1) - PY(y0));
        float tw = (float)std::strlen(n) * 8.0f + 10.0f;
        boxes.push_back({ n, a, { a.getX() + 3.0f, a.getY() + 3.0f, tw, 16.0f } });
    };
    box("BD1", 205, 538, 365, 790); box("BD2", 365, 538, 447, 790); box("SD", 447, 538, 612, 790);
    box("CY", 612, 538, 690, 705);  box("OH", 690, 538, 770, 619);  box("HH", 690, 619, 770, 705);
    box("CL", 612, 705, 770, 790);  box("CP", 770, 538, 853, 790);
    box("HTC", 853, 538, 1032, 619); box("MTC", 853, 619, 1032, 705); box("LTC", 853, 705, 1032, 790);

    /* ------------------------------------------------- the function buttons, left --- */
    const float FL[7] = { 498, 556, 616, 676, 728, 781, 838 };
    const char *fn[7] = { "Rec/ManTrg", "Acc/Bnd", "Sound", "Roll/Flame", "Fill", "A/B", "Pattern" };
    for (int i = 0; i < 7; i++) {
        auto *b = button(PP(162, FL[i]), 24.0f, { 0.0f, -31.0f }, true);
        print(fn[i], PP(162, FL[i] + 21.0f), 12.5f, false, 120.0f);
        switch (i) {
        case 0: b->onPress = [this](const juce::MouseEvent &) { if (!proc.recordOn.load()) proc.beforeRecording(); proc.recordOn.store(proc.recordOn.load() ? 0 : 1); message(proc.recordOn.load() ? "REC: PLAY THE PADS" : "REC OFF"); };
                b->ledLevel = [this] { return proc.recordOn.load() ? (proc.running.load() && (blinkPhase / 6) % 2 ? 0.35f : 1.0f) : 0.0f; }; break;
        case 1: b->onPress = [this](const juce::MouseEvent &) { setMode(mode == ACC ? STEP : ACC); };
                b->ledLevel = [this] { return mode == ACC ? 1.0f : 0.0f; }; break;
        case 2: b->onPress = [this](const juce::MouseEvent &) { setMode(mode == SOUND ? STEP : SOUND); };
                b->ledLevel = [this] { return mode == SOUND ? 1.0f : 0.0f; }; break;
        case 3: b->onPress = [this](const juce::MouseEvent &) { setMode(mode == ROLL ? STEP : ROLL); };
                b->ledLevel = [this] { return mode == ROLL ? 1.0f : 0.0f; }; break;
        case 4: b->onPress = [this](const juce::MouseEvent &) { proc.fillRequest.store(1); };
                b->ledLevel = [this] { return proc.fillArmed.load() ? ((blinkPhase / 4) % 2 ? 1.0f : 0.15f) : 0.0f; }; break;
        case 5: b->onPress = [this](const juce::MouseEvent &) { proc.partB.store(proc.partB.load() ? 0 : 1); message(proc.partB.load() ? "STEPS 17-32 (B)" : "STEPS 1-16 (A)"); };
                b->ledLevel = [this] { return proc.partB.load() ? 1.0f : 0.0f; }; break;
        default: b->onPress = [this](const juce::MouseEvent &) { setMode(mode == PATTERN ? STEP : PATTERN); };
                 b->ledLevel = [this] { return mode == PATTERN ? 1.0f : 0.0f; }; break;
        }
    }
    print("Bank", PP(162, 871), 11.0f);
    /* ------------------------------------------------ the function buttons, right --- */
    const float FR[4] = { 655, 715, 775, 838 };
    const char *rn[4] = { "Play", "Shuffle", "Select", "Shift" };
    for (int i = 0; i < 4; i++) {
        auto *b = button(PP(1120, FR[i]), 24.0f, { 0.0f, -31.0f }, true);
        print(rn[i], PP(1120, FR[i] + 21.0f), 12.5f, false, 120.0f);
        switch (i) {
        case 0: b->onPress = [this](const juce::MouseEvent &) {
                    if (proc.running.load() == 2) { message("THE HOST PLAYS"); return; }
                    if ((int)std::lround(proc.value(P_SEQ_MODE)) == SM_TRIGGER) { message("TRIGGER: SEQ IS OFF"); return; }
                    proc.runRequest.store(proc.running.load() ? 0 : 1);
                };
                b->ledLevel = [this] {
                    if (!proc.running.load()) return 0.0f;
                    int s = proc.step.load();
                    return s >= 0 && s % 4 == 0 ? 1.0f : 0.55f;
                }; break;
        case 1: b->onPress = [this](const juce::MouseEvent &) {
                    auto *p = proc.param(P_SHUFFLE);
                    int st = (int)std::lround(proc.value(P_SHUFFLE) * 6.0f);
                    st = (st + 1) % 7;
                    swtd::gestureBegin(p); p->setValueNotifyingHost((float)st / 6.0f); swtd::gestureEnd(p);
                    touched(P_SHUFFLE);
                };
                b->ledLevel = [this] { return proc.value(P_SHUFFLE) > 0.01f ? 1.0f : 0.0f; }; break;
        case 2: b->onPress = [this](const juce::MouseEvent &) { setMode(mode == SELECT ? STEP : SELECT); };
                b->ledLevel = [this] { return mode == SELECT ? 1.0f : 0.0f; }; break;
        default: b->onPress = [this](const juce::MouseEvent &) { shift = !shift; message(shift ? "SHIFT: STEP FUNCTION" : ""); };
                 b->ledLevel = [this] { return shift ? 1.0f : 0.0f; }; break;
        }
    }
    /* ---------------------------------------------------------- the step buttons --- */
    const char *top[16] = { "1/C", "2/C#", "3/D", "4/D#", "5/E", "6/F", "7/F#", "8/G", "9/G#", "10/A", "11/A#", "12/B",
                            "13/C", "14/1.Oct", "15/2.Oct", "16/3.Oct" };
    const char *b1[16] = { "CV1", "CV2/3", "BD1", "BD2", "SD", "RS", "CY", "OH", "HH", "CL", "CP", "LTC", "MTC", "HTC", "CB", "MA" };
    const char *b2[16] = { "Step Length", "Scale", "AB On/Off", "St Patt", "Cl Patt", "Set A", "Set B", "Set C", "Dump",
                           "Roll Rec", "Knob Rec", "Meas", "Sync", "Gate", "Man/Step", "Setup" };
    for (int i = 0; i < 16; i++) {
        auto *b = button(PP(stepX(i), 838), 24.0f, { 0.0f, -31.0f }, true);
        b->onPress = [this, i](const juce::MouseEvent &e) { stepPressed(i, e); };
        b->ledLevel = [this, i] { return stepLed(i); };
        print(top[i], PP(stepX(i), 797), 11.5f, false, 90.0f);
        print(b1[i], PP(stepX(i), 859), 12.5f, false, 90.0f);
        print(b2[i], PP(stepX(i), 871), 10.0f, false, 90.0f);
    }

    /* ========================================================== the EDIT strip === */
    const float EY = EDIT_Y;
    auto head = [&](const juce::String &t, float x0, float x1) {
        boxes.push_back({ t, { x0, EY + 10.0f, x1 - x0, (float)H - EY - 22.0f }, { (x0 + x1) * 0.5f - 70.0f, EY + 14.0f, 140.0f, 18.0f } });
    };
    /* the mixer: each instrument's pan and level, its LED */
    head("MIXER", 26, 900);
    for (int i = 0; i < FB_NINST; i++) {
        float cx = 26.0f + 31.0f + 62.0f * (float)i;
        knob(P_PAN + i, K::PAN, { cx, EY + 58.0f }, nullptr);
        auto *f = new Fader(*this, P_LEVEL + i, (juce::uint32)(i * 977 + 13));
        owned.emplace_back(f); controls.push_back(f); addAndMakeVisible(f);
        f->setBounds(juce::Rectangle<float>(cx - 22.0f, EY + 92.0f, 44.0f, Fader::TRAVEL + 30.0f).toNearestInt());
        print(FB_INST_NAME[i], { cx, EY + 252.0f }, 12.5f);
    }
    head(juce::String::fromUTF8("SOUND \xc2\xb7 CV3"), 920, 1300);
    const int cv[10] = { P_BD_DIST, P_SD_PITCH, P_RS_TUNE, P_CY_TUNE, P_OH_TUNE, P_HH_TUNE, P_CP_TRIG, P_TT_NOISE, P_CB_TUNE, P_MA_DECAY };
    const char *cvn[10] = { "BD:Dist", "SD:Pitch", "RS:Tune", "CY:Tune", "OH:Tune", "HH:Tune", "CP:Trig", "TT:Noise", "CB:Tune", "MA:Dec" };
    for (int i = 0; i < 10; i++) knob(cv[i], K::SMALL, { 920.0f + 40.0f + 75.0f * (float)(i % 5), EY + 82.0f + 112.0f * (float)(i / 5) }, cvn[i]);
    head("MASTER", 1320, 1540);
    knob(P_ACCENT, K::SMALL, { 1372.0f, EY + 82.0f }, "Accent");
    knob(P_SHUFFLE, K::SMALL, { 1462.0f, EY + 82.0f }, "Shuffle");
    knob(P_DRIVE, K::SMALL, { 1372.0f, EY + 194.0f }, "Drive");
    knob(P_VOLUME, K::SMALL, { 1462.0f, EY + 194.0f }, "Volume");
    addAndMakeVisible(meter);
    meter.setBounds(1512, (int)EY + 52, 16, 190);
    head(juce::String::fromUTF8("KIT \xc2\xb7 PATTERN"), 1560, 1850);
    addAndMakeVisible(display);
    display.setBounds(1570, (int)EY + 44, 270, 66);
    auto eb = [&](float x, float y, const char *label, bool hasLed = true) {
        auto *b = button({ x, y }, 20.0f, { 0.0f, -25.0f }, hasLed);
        print(label, { x, y + 21.0f }, 11.5f, false, 80.0f);
        return b;
    };
    {
        auto *b = eb(1580, EY + 162, "<KIT", false);
        b->onPress = [this](const juce::MouseEvent &) { int n = proc.getNumPrograms(); proc.setCurrentProgram((proc.getCurrentProgram() + n - 1) % n); lastTouched = -1; };
        b->ledLevel = [] { return 0.0f; };
        b = eb(1630, EY + 162, "KIT>", false);
        b->onPress = [this](const juce::MouseEvent &) { proc.setCurrentProgram((proc.getCurrentProgram() + 1) % proc.getNumPrograms()); lastTouched = -1; };
        b->ledLevel = [] { return 0.0f; };
        b = eb(1730, EY + 162, "UNDO");
        b->onPress = [this](const juce::MouseEvent &) { message(proc.history.canUndo() ? "UNDO: " + proc.history.undoLabel() : juce::String("NOTHING TO UNDO")); proc.history.undo(); lastTouched = -1; };
        b->ledLevel = [this] { return proc.history.canUndo() ? 1.0f : 0.0f; };
        b = eb(1780, EY + 162, "REDO");
        b->onPress = [this](const juce::MouseEvent &) { message(proc.history.canRedo() ? "REDO: " + proc.history.redoLabel() : juce::String("NOTHING TO REDO")); proc.history.redo(); lastTouched = -1; };
        b->ledLevel = [this] { return proc.history.canRedo() ? 1.0f : 0.0f; };
        b = eb(1680, EY + 162, "SAVE", false);
        b->ledLevel = [] { return 0.0f; };
        b->onPress = [this](const juce::MouseEvent &) {
            auto *w = new juce::AlertWindow("SAVE KIT", "A name for this kit:", juce::MessageBoxIconType::NoIcon, this);
            w->addTextEditor("name", proc.getProgramName(proc.getCurrentProgram()));
            w->addButton("SAVE", 1, juce::KeyPress(juce::KeyPress::returnKey));
            w->addButton("CANCEL", 0, juce::KeyPress(juce::KeyPress::escapeKey));
            juce::Component::SafePointer<juce::Component> open(this);
            w->enterModalState(true, juce::ModalCallbackFunction::create([this, w, open](int r) {
                if (open == nullptr) return;   /* (the window was closed while the dialog was open) */
                if (r == 1) message(proc.saveKit(w->getTextEditorContents("name")) < 0 ? "COULD NOT SAVE" : "KIT SAVED");
            }), true);
        };
        /* SYNC: the sequencer with the DAW (lit), on its own clock (blinking), or off: TRIGGER, the notes and pads only */
        b = eb(1830, EY + 162, "SYNC");
        b->onPress = [this](const juce::MouseEvent &e) {
            auto *p = proc.param(P_SEQ_MODE);
            int m = ((int)std::lround(proc.value(P_SEQ_MODE)) + (e.mods.isShiftDown() ? 2 : 1)) % 3;
            swtd::gestureBegin(p); p->setValueNotifyingHost(p->convertTo0to1((float)m)); swtd::gestureEnd(p);
            message(m == SM_DAW ? "SEQ: DAW SYNC" : m == SM_FREE ? "SEQ: FREE RUN (PLAY)" : "TRIGGER: NOTES & PADS");
        };
        b->ledLevel = [this] {
            int m = (int)std::lround(proc.value(P_SEQ_MODE));
            return m == SM_DAW ? 1.0f : m == SM_FREE ? ((blinkPhase / 8) % 2 ? 1.0f : 0.25f) : 0.0f;
        };
        /* the display: a click shows the kits */
        display.onClick = [this] {
            juce::PopupMenu menu;
            int cur = proc.getCurrentProgram();
            for (int i = 0; i < proc.getNumPrograms(); i++) {
                if (i == FB_NKITS) menu.addSeparator();
                menu.addItem(i + 1, juce::String(i + 1).paddedLeft('0', 2) + "  " + proc.getProgramName(i), true, i == cur);
            }
            menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&display), [this](int r) {
                if (r > 0) { proc.setCurrentProgram(r - 1); lastTouched = -1; }
            });
        };
        for (int k = 0; k < 4; k++) {
            auto *bb = eb(1580.0f + 250.0f / 3.0f * (float)k, EY + 236.0f, k == 0 ? "BANK A" : k == 1 ? "B" : k == 2 ? "C" : "D");
            bb->onPress = [this, k](const juce::MouseEvent &) { proc.bank.store(k); message(juce::String("BANK ") + (char)('A' + k)); };
            bb->ledLevel = [this, k] { return proc.bank.load() == k ? 1.0f : 0.0f; };
        }
    }
    /* the hot spots for the grime: the steps and functions get the most */
    for (int i = 0; i < 16; i += 3) hot.push_back(PP(stepX(i), 845));
    hot.push_back(PP(1100, 590));
}

/* ------------------------------------------------------------------------- the step buttons --- */
int Panel::shownStep(int i) const { return (proc.partB.load() ? 16 : 0) + i; }

juce::String Panel::patternName(int p) const
{
    juce::String s = juce::String::charToString((juce::juce_wchar)('A' + p / 16)) + juce::String(p % 16 + 1).paddedLeft('0', 2);
    return s + " " + (p < 16 ? juce::String(FB_PATTERN_NAMES[p]) : juce::String("USER"));
}

float Panel::stepLed(int i) const
{
    const int cur = proc.pattern.load(), sel = proc.selected.load();
    const fb_pattern_t &pt = const_cast<FbProcessor &>(proc).patterns()[cur];
    const int idx = shownStep(i);
    const bool blink = (blinkPhase / 5) % 2 == 0;
    switch (mode) {
    case PATTERN: {
        int b = proc.bank.load(), p = b * 16 + i;
        if (proc.nextPattern.load() == p) return blink ? 1.0f : 0.1f;
        return cur == p ? 1.0f : 0.0f;
    }
    case SELECT: return i >= 2 && sel == i - 2 ? 1.0f : 0.0f;
    case SOUND: {
        if (i < 2) return 0.0f;
        auto now = Panel::now();
        return now - flashAt[i - 2] < 90 ? 1.0f : (sel == i - 2 ? 0.25f : 0.0f);
    }
    case LENGTH: return idx < pt.len ? (blink ? 1.0f : 0.5f) : 0.0f;
    default: break;
    }
    if (shift) return 0.0f;
    uint8_t s = pt.steps[idx][sel];
    bool on = mode == ACC ? (s & ST_ACC) != 0 : mode == ROLL ? ((s & ST_ROLL_MASK) != 0) : (s & ST_ON) != 0;
    float v = on ? 1.0f : 0.0f;
    if (mode == ROLL && on && ((s & ST_ROLL_MASK) >> ST_ROLL_SHIFT) == RL_FLAM) v = blink ? 1.0f : 0.4f;
    if (idx >= pt.len && !(pt.len <= 16 && idx >= 16)) v *= 0.3f;   /* (past the pattern's end; B of a short one is its fill) */
    if (proc.running.load() && proc.step.load() == idx) v = on ? 0.12f : 1.0f;   /* the step playing */
    return v;
}

void Panel::setMode(Mode m)
{
    mode = m;
    const juce::String inst = FB_INST_NAME[proc.selected.load()];
    switch (m) {
    case ACC: message("ACCENTS: " + inst); break;
    case ROLL: message("ROLL/FLAM: " + inst); break;
    case SOUND: message("PADS: STEPS 3-16"); break;
    case PATTERN: message(juce::String("PATTERN, BANK ") + (char)('A' + proc.bank.load())); break;
    case SELECT: message("SELECT: STEPS 3-16"); break;
    case LENGTH: message("LENGTH: LAST STEP?"); break;
    default: break;
    }
}

void Panel::instPressed(int i)
{
    if (mode == MUTE || shift) {
        auto m = proc.muteMask.load() ^ (1u << i);
        proc.muteMask.store(m);
        message(juce::String(FB_INST_NAME[i]) + ((m >> i) & 1u ? " MUTED" : " ON"));
        shift = false;
        return;
    }
    proc.selected.store(i);
    proc.pad(i, 0.8f);
    if (mode == SELECT) mode = STEP;
    message(juce::String("EDIT ") + FB_INST_NAME[i]);
}

void Panel::stepPressed(int i, const juce::MouseEvent &e)
{
    fb_pattern_t *pats = proc.patterns();
    const int cur = proc.pattern.load(), sel = proc.selected.load();
    fb_pattern_t &pt = pats[cur];
    const juce::String name = patternName(cur).substring(0, 3);
    if (shift) {
        shift = false;
        switch (i) {
        case 0: setMode(LENGTH); return;
        case 2: proc.beforePattern(cur, "A/B"); pt.len = (uint8_t)(pt.len > 16 ? 16 : 32); message(pt.len > 16 ? "A/B ON: 32 STEPS" : "A/B OFF: 16 STEPS"); return;
        case 3: clipboard.assign(1, pt); message("COPIED " + name); return;
        case 4: { proc.beforePattern(cur, "CLEAR"); uint8_t len = pt.len; std::memset(&pt, 0, sizeof pt); pt.len = len; message("CLEARED " + name); return; }
        case 5: if (!clipboard.empty()) { proc.beforePattern(cur, "PASTE"); pt = clipboard[0]; message("PASTED TO " + name); } else message("NOTHING COPIED"); return;
        case 8: {                                                          /* HH "Dump": the MIDI out on or off */
            auto *p = proc.param(P_MIDI_OUT);
            bool on = proc.value(P_MIDI_OUT) < 0.5f;
            swtd::gestureBegin(p); p->setValueNotifyingHost(on ? 1.0f : 0.0f); swtd::gestureEnd(p);
            message(on ? "MIDI OUT ON" : "MIDI OUT OFF");
            return;
        }
        case 14: {                                                         /* the outs: all on the main one, or the single outs */
            toggleOuts();
            return;
        }
        case 12: {                                                         /* MTC "Sync": the sequencer's mode */
            auto *p = proc.param(P_SEQ_MODE);
            int m = ((int)std::lround(proc.value(P_SEQ_MODE)) + 1) % 3;
            swtd::gestureBegin(p); p->setValueNotifyingHost(p->convertTo0to1((float)m)); swtd::gestureEnd(p);
            message(m == SM_DAW ? "SEQ: DAW SYNC" : m == SM_FREE ? "SEQ: FREE RUN (PLAY)" : "TRIGGER: NOTES & PADS");
            return;
        }
        case 15: {                                                         /* MA "Setup": the oscillators' quality */
            auto *p = proc.param(P_QUALITY);
            swtd::gestureBegin(p); p->setValueNotifyingHost(proc.value(P_QUALITY) > 0.5f ? 0.0f : 1.0f); swtd::gestureEnd(p);
            message(proc.value(P_QUALITY) > 0.5f ? "QUALITY HIGH" : "QUALITY ECO");
            return;
        }
        default: message("-"); return;
        }
    }
    switch (mode) {
    case PATTERN: {
        int p = proc.bank.load() * 16 + i;
        proc.patternRequest.store(p);
        message(patternName(p));
        return;
    }
    case SELECT:
        if (i >= 2) { proc.selected.store(i - 2); mode = STEP; message(juce::String("EDIT ") + FB_INST_NAME[i - 2]); }
        return;
    case SOUND:
        if (i >= 2) { proc.pad(i - 2, e.mods.isShiftDown() ? 1.0f : 0.8f); flashAt[i - 2] = Panel::now(); }
        return;
    case LENGTH:
        proc.beforePattern(cur, "LENGTH");
        pt.len = (uint8_t)(shownStep(i) + 1);
        message("LENGTH " + juce::String(pt.len));
        mode = STEP;
        return;
    default: break;
    }
    int idx = shownStep(i);
    proc.beforePattern(cur, "STEPS");
    uint8_t &s = pt.steps[idx][sel];
    if (mode == ACC) s = (s & ST_ACC) ? (uint8_t)(s & ~ST_ACC) : (uint8_t)(s | ST_ACC | ST_ON);
    else if (mode == ROLL) {
        int r = ((s & ST_ROLL_MASK) >> ST_ROLL_SHIFT) + 1;
        if (r >= RL_COUNT) r = RL_NONE;
        s = (uint8_t)((s & ~ST_ROLL_MASK) | (r << ST_ROLL_SHIFT) | (r ? ST_ON : 0));
        const char *rn[RL_COUNT] = { "NONE", "FLAM", "ROLL 2", "ROLL 3", "ROLL 4" };
        message(juce::String(FB_INST_NAME[sel]) + " " + juce::String(idx + 1) + ": " + rn[r]);
    } else s = (s & ST_ON) ? 0 : ST_ON;
}

/* ---------------------------------------------------------------------------------- display --- */
void Panel::updateDisplay()
{
    auto now = Panel::now();
    int prog = proc.getCurrentProgram();
    juce::String l1 = "KIT " + juce::String(prog + 1).paddedLeft('0', 2) + " " + proc.getProgramName(prog);
    juce::String l2;
    if (msg.isNotEmpty() && now - messageAt < 1800) l2 = msg;
    else if (lastTouched >= 0 && now - touchedAt < 2200) {
        juce::String n = proc.param(lastTouched)->getName(20), v = fbValueText(lastTouched, proc.value(lastTouched));
        l2 = n.substring(0, 19 - v.length()).paddedRight(' ', 20 - v.length()) + v;
    } else {
        int r = proc.running.load();
        int sm = (int)std::lround(proc.value(P_SEQ_MODE));
        juce::String bpm = juce::String(sm == SM_DAW ? "DAW " : sm == SM_FREE ? "FREE " : "TRIG ") + juce::String((int)std::lround(proc.bpm.load())) + (r ? "\x02" : " ");
        auto pn = patternName(proc.pattern.load());
        if (proc.nextPattern.load() >= 0) pn = pn.substring(0, 3) + ">" + patternName(proc.nextPattern.load()).substring(0, 3);
        l2 = pn.substring(0, 19 - bpm.length()).paddedRight(' ', 20 - bpm.length()) + bpm;
    }
    l1 = l1.substring(0, 20); l2 = l2.substring(0, 20);
    if (l1 != display.line1 || l2 != display.line2) { display.line1 = l1; display.line2 = l2; display.repaint(); }
}

void Panel::timerCallback()
{
    if (int p = watch.poll(proc); p >= 0 && p < FB_NPARAM) touched(p);
    if (const bool o = proc.singleOuts.load() != 0; o != outsKey.on) { outsKey.on = o; outsKey.repaint(); }   /* a project loaded */
    blinkPhase++;
    auto now = Panel::now();
    for (int i = 0; i < FB_NINST; i++) {
        auto h = proc.hits[i].load();
        if (h != lastHits[i]) { lastHits[i] = h; flashAt[i] = now; }
    }
    for (auto *c : controls) if (c->changed()) c->repaint();
    for (auto *b : buttons) {
        float v = b->ledLevel ? b->ledLevel() : 0.0f;
        if (std::abs(v - b->shown) > 0.01f) { b->shown = v; b->repaint(); }
    }
    float m = proc.meter.load();
    if (std::abs(m - meter.shown) > 0.003f) { meter.shown = m; meter.repaint(); }
    updateDisplay();
}

/* ------------------------------------------------------------------------ the static picture --- */
void Panel::paintBackground(juce::Graphics &g)
{
    using namespace fb_art;
    auto &F = Fonts::get();
    g.fillAll(Colour(0xff0b0b0c));
    /* the EDIT strip: its own plate under the instrument, charcoal powder coat; fingerprints by the faders */
    {
        std::vector<fb_art::Print> pr = { { { 300, 150 }, 9.0f, 0.5f, 31 }, { { 1180, 120 }, 8.5f, -0.4f, 32 }, { { 1700, 160 }, 9.0f, 1.0f, 33 } };
        auto plate = powderCoat(W, H - HW_H, ART, Colour(0xff2b2c2f), 0x7711u, 0.0f, EDIT_Y, pr);
        g.setOpacity(1.0f); g.drawImage(plate, juce::Rectangle<float>(0, EDIT_Y, (float)W, (float)(H - HW_H)), juce::RectanglePlacement::stretchToFit);
        juce::ColourGradient sh(Colour(0xd0000000), 0, EDIT_Y, Colour(0x00000000), 0, EDIT_Y + 26.0f, false);
        g.setGradientFill(sh); g.fillRect(0.0f, EDIT_Y, (float)W, 26.0f);
        g.setColour(Colour(0x30ffffff)); g.drawHorizontalLine(H - 1, 0, (float)W);
    }
    /* the case's back with its sockets */
    rearStrip(g, { FACE_X, 0, FACE_W, FACE_Y });
    {
        const float rearX[12] = { 228, 318, 403, 467, 532, 650, 723, 806, 876, 952, 1025, 1135 };
        for (int i = 0; i < 12; i++) {
            P2 c(PX(rearX[i]), 27.0f);
            if (i == 0) rearJack(g, c, 9.0f, 3);
            else if (i == 1) rearSwitch(g, c);
            else if (i < 5) rearMidi(g, c, 15.0f);
            else rearJack(g, c, 13.0f, (juce::uint32)i);
        }
    }
    /* the face: ground aluminium; polished where hands go (the steps, the functions, the data knob, the instruments),
       fingerprints there */
    {
        auto loc = [](float x, float y) { return P2(PX(x) - FACE_X, PY(y) - FACE_Y); };
        auto rect = [&](float x0, float y0, float x1, float y1) { auto a = loc(x0, y0), b = loc(x1, y1); return juce::Rectangle<float>(a, b); };
        std::vector<juce::Rectangle<float>> wear = { rect(200, 825, 1080, 852), rect(150, 480, 175, 850), rect(1085, 560, 1130, 850),
                                                     rect(215, 498, 1060, 512), rect(1085, 565, 1115, 592) };
        std::vector<fb_art::Print> pr = { { loc(1112, 600), 9.5f, 0.6f, 11 }, { loc(470, 852), 9.0f, -0.3f, 12 }, { loc(860, 848), 8.5f, 0.2f, 13 },
                                  { loc(176, 640), 9.0f, 1.1f, 14 }, { loc(300, 520), 8.0f, -0.8f, 15 }, { loc(1135, 820), 9.0f, 0.4f, 16 },
                                  { loc(700, 585), 8.5f, 1.4f, 17 } };
        auto fc = groundMetal((int)FACE_W, (int)FACE_H, ART, Colour(0xffaeb2b7), 0x7A2Bu, FACE_X, FACE_Y, wear, pr);
        g.setOpacity(1.0f); g.drawImage(fc, juce::Rectangle<float>(FACE_X, FACE_Y, FACE_W, FACE_H), juce::RectanglePlacement::stretchToFit);
        /* its top edge, under the back: a fine bevel catching the lamp */
        g.setColour(Colour(0x90ffffff)); g.drawHorizontalLine((int)FACE_Y, FACE_X, FACE_X + FACE_W);
        g.setColour(Colour(0x30000000)); g.drawHorizontalLine((int)FACE_Y + 2, FACE_X, FACE_X + FACE_W);
        scratches(g, { FACE_X, FACE_Y, FACE_W, FACE_H }, 0x5C5Cu, Colour(0x50ffffff), Colour(0x30000000));
    }
    {   /* its bottom edge: the extrusion, a lip catching the light */
        juce::Rectangle<float> lip(FACE_X, FACE_Y + FACE_H, FACE_W, EDIT_Y - FACE_Y - FACE_H);
        juce::ColourGradient lg(Colour(0xff9a9da1), 0, lip.getY(), Colour(0xff1c1d1f), 0, lip.getBottom(), false);
        lg.addColour(0.3, Colour(0xff5c5f63));
        g.setGradientFill(lg); g.fillRect(lip);
        g.setColour(Colour(0x55ffffff)); g.drawHorizontalLine((int)lip.getY(), lip.getX(), lip.getRight());
        g.setColour(Colour(0x22ffffff)); g.drawHorizontalLine((int)lip.getY() + 2, lip.getX(), lip.getRight());
    }
    /* the print: black on the metal, white on the EDIT strip; a hair worn in places */
    juce::Random rnd(0x51A7);
    auto ink = [&](float a, float y = 0.0f) { return (y >= EDIT_Y ? INK_EDIT : INK).withAlpha(juce::jlimit(0.0f, 1.0f, a)); };
    g.setColour(ink(0.85f));
    g.drawRect(juce::Rectangle<float>(PX(122), PY(423), PX(1160) - PX(122), PY(893) - PY(423)), 1.4f);
    g.drawLine(PX(205), PY(538), PX(1032), PY(538), 1.3f);
    for (float x : { 205.0f, 365.0f, 447.0f, 612.0f, 690.0f, 770.0f, 853.0f, 1032.0f })
        g.drawLine(PX(x), PY(538), PX(x), PY(788), 1.3f);
    g.drawLine(PX(690), PY(619), PX(770), PY(619), 1.3f);
    g.drawLine(PX(612), PY(705), PX(770), PY(705), 1.3f);
    g.drawLine(PX(853), PY(619), PX(1032), PY(619), 1.3f);
    g.drawLine(PX(853), PY(705), PX(1032), PY(705), 1.3f);
    for (auto &b : boxes) {
        if (b.area.getY() >= EDIT_Y) continue;
        g.setFont(F.label(12.0f)); g.setColour(ink(0.92f));
        g.drawText(b.name, b.tab.translated(2.0f, 0), juce::Justification::centredLeft);
    }
    /* the CV3 list */
    {
        juce::Rectangle<float> r(PX(1043), PY(648), PX(1098) - PX(1043), PY(775) - PY(648));
        g.setColour(ink(0.85f)); g.drawRect(r, 1.2f);
        const char *l[11] = { "CV3", "BD:Dist", "SD:Pitch", "RS:Tune", "CY:Tune", "OH:Tune", "HH:Tune", "CP:Trig", "TT:Noise", "CB:Tune", "MA:Dec" };
        g.setFont(F.label(11.6f));
        for (int i = 0; i < 11; i++) {
            g.setColour(ink(0.9f));
            g.drawText(l[i], juce::Rectangle<float>(r.getX() + 4, r.getY() + 2.0f + 18.0f * (float)i, r.getWidth() - 6, 16), juce::Justification::centredLeft);
        }
    }
    /* "Data" underlined */
    g.setColour(ink(0.85f)); g.drawLine(PX(1100) - 18, PY(575) + 71, PX(1100) + 18, PY(575) + 71, 1.0f);
    /* the scales */
    for (auto &s : scales) {
        if (s.first < 0) {                                   /* (the EDIT strip's small ones: ticks only) */
            int n = 10;
            for (int i = 0; i <= n; i++) {
                float a = -0.75f * PI + 1.5f * PI * (float)i / (float)n;
                bool major = i == 0 || i == n || (s.data && i == n / 2);
                float r0 = s.r - (major ? 4.0f : 2.5f), r1 = s.r;
                g.setColour(ink(major ? 0.9f : 0.6f, s.c.y));
                g.drawLine(s.c.x + std::sin(a) * r0, s.c.y - std::cos(a) * r0, s.c.x + std::sin(a) * r1, s.c.y - std::cos(a) * r1, major ? 1.3f : 0.9f);
            }
            continue;
        }
        for (int i = 0; i <= 12; i++) {
            float a = -0.75f * PI + 1.5f * PI * (float)i / 12.0f;
            bool major = i % 2 == 0;
            float r0 = s.r - (major ? 5.0f : 3.0f), r1 = s.r;
            g.setColour(ink(major ? 0.92f : 0.7f));
            g.drawLine(s.c.x + std::sin(a) * r0, s.c.y - std::cos(a) * r0, s.c.x + std::sin(a) * r1, s.c.y - std::cos(a) * r1, major ? 1.4f : 1.0f);
            if (major) {
                float rr = s.r + 9.0f;
                g.setFont(F.label(13.0f));
                g.setColour(ink(0.9f + 0.1f * rnd.nextFloat()));
                g.drawText(juce::String(s.first + i / 2), juce::Rectangle<float>(s.c.x + std::sin(a) * rr - 10, s.c.y - std::cos(a) * rr - 8, 20, 16), juce::Justification::centred);
            }
        }
    }
    /* the faders' slots and scales */
    for (int i = 0; i < FB_NINST; i++) {
        float cx = 26.0f + 31.0f + 62.0f * (float)i, y0 = EDIT_Y + 107.0f, y1 = y0 + Fader::TRAVEL;
        g.setColour(Colour(0xff000000)); g.fillRoundedRectangle(cx - 2.5f, y0 - 6, 5, y1 - y0 + 12, 2.5f);
        g.setColour(Colour(0x30ffffff)); g.drawLine(cx - 2.5f, y1 + 6.5f, cx + 2.5f, y1 + 6.5f, 0.8f);
        for (int t = 0; t <= 8; t++) {
            float y = y0 + (y1 - y0) * (float)t / 8.0f;
            bool major = t % 4 == 0 || t == 2;
            g.setColour(ink(major ? 0.8f : 0.45f, EDIT_Y));
            g.drawLine(cx - 15, y, cx - (major ? 8.0f : 10.0f), y, 1.0f);
            g.drawLine(cx + (major ? 8.0f : 10.0f), y, cx + 15, y, 1.0f);
        }
        /* 0 dB (0.75 of the travel) */
        float y0db = y0 + (y1 - y0) * 0.25f;
        g.setColour(ink(0.9f, EDIT_Y)); g.drawLine(cx - 17, y0db, cx - 7, y0db, 1.3f);
    }
    /* the EDIT strip's heads */
    for (auto &b : boxes) {
        if (b.area.getY() < EDIT_Y) continue;
        auto hf = F.heavy(13.0f);
        float tw = juce::GlyphArrangement::getStringWidth(hf, b.name);
        float cx = b.tab.getCentreX(), hy = b.tab.getCentreY();
        g.setColour(ink(0.55f, EDIT_Y));
        g.drawLine(b.area.getX() + 4, hy, cx - tw * 0.5f - 10, hy, 1.0f);
        g.drawLine(cx + tw * 0.5f + 10, hy, b.area.getRight() - 4, hy, 1.0f);
        g.setColour(ink(0.95f, EDIT_Y)); g.setFont(hf);
        g.drawText(b.name, juce::Rectangle<float>(cx - tw * 0.5f - 4, hy - 9, tw + 8, 18), juce::Justification::centred);
    }
    /* all the labels */
    /* (a size up from the Tanzbär's own print, so it reads at the window's size - users found it too small) */
    /* (and the small print more again: readable on a 1080p screen, the window at ~77 %) */
    constexpr float PRINT = 1.25f, PRINT_SMALL = 1.5f;
    for (auto &p : prints) {
        float h = p.h < 11.0f ? juce::jmin(15.0f, p.h * PRINT_SMALL) : p.h * PRINT;
        g.setFont(p.bold ? F.heavy(h) : F.label(h));
        g.setColour(ink(0.86f + 0.14f * rnd.nextFloat(), p.r.getY()));
        g.drawFittedText(p.text, p.r.expanded(0.0f, (h - p.h) * 0.5f + 1.0f).toNearestInt(), p.j, 1, 0.8f);
    }
    /* the name */
    {
        auto tf = F.heavy(50.0f);
        auto t = juce::String::fromUTF8("MF-Franzb\xc3\xa4r");
        g.setFont(tf); g.setColour(ink(0.97f));
        g.drawText(t, juce::Rectangle<float>(PX(745), PY(430), PX(1062) - PX(745), 50), juce::Justification::centred);
        g.setFont(F.heavy(19.5f));
        g.drawText("Analoger Drumcomputer", juce::Rectangle<float>(PX(745), PY(468), PX(1062) - PX(745), 22), juce::Justification::centred);
        g.setFont(F.label(10.5f)); g.setColour(ink(0.45f));
        g.drawText("swtdr34mz", juce::Rectangle<float>(PX(1060) - 80, PY(882), 76, 12), juce::Justification::centredRight);
    }
    /* the jacks */
    for (size_t i = 0; i < jacks.size(); i++) jack(g, jacks[i], 9.5f, (juce::uint32)(i * 7 + 1));
    /* screws: the face's bottom corners, the EDIT strip's corners */
    screw(g, { FACE_X + 14.0f, FACE_Y + FACE_H - 12.0f }, 5.0f, 51, true);
    screw(g, { FACE_X + FACE_W - 14.0f, FACE_Y + FACE_H - 12.0f }, 5.0f, 52, true);
    for (float x : { 12.0f, (float)W - 12.0f })
        for (float y : { EDIT_Y + 16.0f, (float)H - 14.0f }) screw(g, { x, y }, 5.5f, (juce::uint32)(x + y), false);
    scratches(g, { 0, EDIT_Y + 4.0f, (float)W, (float)(H - HW_H) - 4.0f }, 0x3131u, Colour(0x30ffffff), Colour(0x40000000));
    /* the cheeks, over the face's edges, and their shadow on it */
    auto cl = woodCheek(CHEEK, HW_H, ART, false, 0.0f);
    auto cr = woodCheek(CHEEK, HW_H, ART, true, (float)(W - CHEEK));
    for (int s = 0; s < 2; s++) {
        float x0 = s ? (float)(W - CHEEK) : (float)CHEEK;
        juce::ColourGradient sh(Colour(0xa0000000), x0, 0, Colour(0x00000000), x0 + (s ? -16.0f : 16.0f), 0, false);
        g.setGradientFill(sh);
        g.fillRect(s ? juce::Rectangle<float>(x0 - 16, 0, 16, (float)HW_H) : juce::Rectangle<float>(x0, 0, 16, (float)HW_H));
    }
    g.setOpacity(1.0f); g.drawImage(cl, juce::Rectangle<float>(0, 0, (float)CHEEK, (float)HW_H), juce::RectanglePlacement::stretchToFit);
    g.setOpacity(1.0f); g.drawImage(cr, juce::Rectangle<float>((float)(W - CHEEK), 0, (float)CHEEK, (float)HW_H), juce::RectanglePlacement::stretchToFit);
}

/* the picture is the same for every window: made once, kept while an editor is open */
static juce::Image *backgroundCache = nullptr;
void Panel::paint(juce::Graphics &g)
{
    if (backgroundCache == nullptr) {
        backgroundCache = new juce::Image(swtd::picture(juce::Image::RGB, (int)(W * ART), (int)(H * ART), true));
        juce::Graphics bg(*backgroundCache);
        bg.addTransform(juce::AffineTransform::scale(ART));
        paintBackground(bg);
    }
    g.setOpacity(1.0f); g.drawImage(*backgroundCache, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}
void releaseBackground() { delete backgroundCache; backgroundCache = nullptr; }

/* the section zoom's sections: each box, its name its tab */
std::vector<szoom::Section> Panel::zoomSections() const
{
    std::vector<szoom::Section> v;
    for (auto &b : boxes) v.push_back({ b.area, b.tab });
    return v;
}

/* ----------------------------------------------------------------------------------- editor --- */
FbEditor::FbEditor(FbProcessor &p) : AudioProcessorEditor(&p), proc(p), panel(p)
{
    setWantsKeyboardFocus(true);
    /* the size: the project's (or, in a new instance, the last one used); read before the limits below, which resize
       the editor on their own */
    /* (never set: as large as the screen comfortably allows, at most the panel's own size) */
    float s = proc.uiScale.load();
    if (s <= 0.0f) {
        auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
        if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            area = d->userArea;
        /* at most 100 %, ~70 % of the screen: hosts add their own frame */
        s = juce::jmin(0.72f * (float)(area.getWidth() - 40) / (float)fb_ui::Panel::W, 0.72f * (float)(area.getHeight() - 90) / (float)fb_ui::Panel::H, 1.0f);
    }
    s = juce::jlimit(0.35f, 1.5f, s);
    addAndMakeVisible(panel);
    zoom.setSections(panel.zoomSections());
    setResizable(true, true);
    getConstrainer()->setFixedAspectRatio((double)fb_ui::Panel::W / fb_ui::Panel::H);
    setResizeLimits(fb_ui::Panel::W * 7 / 20, fb_ui::Panel::H * 7 / 20, fb_ui::Panel::W * 3 / 2, fb_ui::Panel::H * 3 / 2);
    ready = true;
    setSize((int)std::lround(fb_ui::Panel::W * s), (int)std::lround(fb_ui::Panel::H * s));
    help.withManual(kManual, juce::String::fromUTF8("MF FRANZBÄR"));
    addAndMakeVisible(help);
    help.place(0.6f, 0.113f, 0.014f);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (auto *k = dynamic_cast<fb_ui::Control *>(&c)) { int i = k->index(); if (i >= 0 && i < (int)proc.getParameters().size()) f.param = proc.param(i); }
        return f;
    });
}

FbEditor::~FbEditor() { FbProcessor::rememberScale(proc.uiScale.load()); }

void FbEditor::resized()
{
    help.place(0.6f, 0.113f, 0.014f);
    float s = (float)getWidth() / (float)fb_ui::Panel::W;
    zoom.resized();
    if (ready) proc.uiScale.store(s);
}
