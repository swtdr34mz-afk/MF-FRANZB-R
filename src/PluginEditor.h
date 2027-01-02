/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* MF FRANZBAER's panel: the drum computer as it stands on the desk - oiled oak cheeks, the sockets of its back
 * showing over the top edge, the black powder-coated face with its white print, 31 knobs on their 0..6 scales, the
 * instrument buttons, the function buttons left and right, the 16 step buttons with their LEDs. Under it the EDIT strip
 * holds what the hardware hides: the mixer (level and pan of each instrument), the CV3 sounds, the master and the
 * kits with a dot-matrix display. Drawn at 1876 x 1150 and scaled to the window. */
#pragma once
#include "TipsText.h"
#include "ManualText.h"
#include "PluginProcessor.h"
#include "SectionZoom.h"
#include "../common/SwtdPicture.h"

juce::String fbValueText(int i, float v);

namespace fb_ui {

struct Fonts {
    juce::Typeface::Ptr regular, bold;
    static Fonts &get();
    static void release();
    juce::Font label(float h) const;
    juce::Font heavy(float h) const;
};

class Panel;

struct UiResources {
    UiResources() = default;
    ~UiResources();
};

/* a control on the panel bound to a parameter; a right click opens the host's menu for it (MIDI learn ...) */
class Control : public juce::Component
{
public:
    Control(Panel &p, int param);
    int index() const { return param; }
    float value() const;
    float lo() const;
    float hi() const;
    void setValue(float v);
    void begin();
    void end();
    bool changed();
protected:
    bool hostMenu(const juce::MouseEvent &e);
    bool menuClick = false;
    Panel &panel;
    int param;
    float drawn = -100.0f;
};

class Knob : public Control
{
public:
    enum Kind { MAIN, SMALL, DATA, PAN };
    Knob(Panel &p, int param, Kind k, juce::uint32 variant);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    float diameter() const;
    Kind kind;
    juce::uint32 variant;
private:
    float startV = 0;
};

class Fader : public Control
{
public:
    Fader(Panel &p, int pr, juce::uint32 v) : Control(p, pr), variant(v) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    static constexpr float TRAVEL = 108.0f;
    juce::uint32 variant;
private:
    float startV = 0;
};

/* an LED that is a switch: TOM or CONGA */
class LedSwitch : public Control
{
public:
    LedSwitch(Panel &p, int pr) : Control(p, pr) {}
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
};

/* a panel button: a black cap, its LED beside it (or none); what it does is the panel's */
class HwButton : public juce::Component
{
public:
    HwButton(Panel &p, float capD, juce::Point<float> ledOffset, bool hasLed, juce::uint32 variant);
    std::function<void(const juce::MouseEvent &)> onPress;
    std::function<float()> ledLevel;          /* 0 .. 1 */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    float shown = -1.0f;
    juce::Point<float> capCentre() const;
private:
    Panel &panel;
    float capD;
    juce::Point<float> ledOff;
    bool hasLed, down = false;
    juce::uint32 variant;
};

/* the dot-matrix display: two lines of 20 characters, red */
class Display : public juce::Component
{
public:
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override { if (onClick) onClick(); }
    juce::String line1, line2;
    std::function<void()> onClick;            /* (the kits as a menu) */
};

/* a column of LEDs: the main out's level */
class Meter : public juce::Component
{
public:
    explicit Meter(Panel &p) : panel(p) {}
    void paint(juce::Graphics &) override;
    float shown = 0.0f;
private:
    Panel &panel;
};

struct Box { juce::String name; juce::Rectangle<float> area, tab; };

class Panel : public juce::Component, private juce::Timer
{
public:
    explicit Panel(FbProcessor &p);
    void paint(juce::Graphics &) override;
    void touched(int index);
    swtd::ParamWatch watch;  /* (controller and automation moves show in the display too) */
    void message(const juce::String &m);
    void refresh() { timerCallback(); }       /* (the LEDs and the display now, not at the next tick) */
    /* the panel's clock (ms): the system's, or one set from outside (a film of the panel, frame by frame) */
    static std::function<juce::uint32()> clock;
    static juce::uint32 now() { return clock ? clock() : juce::Time::getMillisecondCounter(); }
    FbProcessor &proc;
    static constexpr int W = 1876, H = 1150, CHEEK = 110, HW_H = 880;
    std::vector<szoom::Section> zoomSections() const;
    juce::uint32 blinkPhase = 0;

    enum Mode { STEP, ACC, ROLL, SOUND, PATTERN, SELECT, LENGTH, MUTE };
    Mode mode = STEP;
    bool shift = false;

private:
    void timerCallback() override;
    void build();
    void paintBackground(juce::Graphics &g);
    Knob *knob(int param, Knob::Kind k, juce::Point<float> c, const char *label, const char *label2 = nullptr);
    HwButton *button(juce::Point<float> c, float d, juce::Point<float> ledOff, bool hasLed);
    void stepPressed(int i, const juce::MouseEvent &e);
    void instPressed(int i);
    void setMode(Mode m);
    float stepLed(int i) const;
    int shownStep(int i) const;               /* the pattern's step a button shows */
    juce::String patternName(int p) const;
    void updateDisplay();

    std::vector<std::unique_ptr<juce::Component>> owned;
    std::unique_ptr<juce::Component> phone;      /* PHONE: the phone remote's QR code */
    /* OUTS beside PHONE, the same as SHIFT + CB: its lamp is on while the drums go to their own outs */
    struct OutsKey : juce::Component, juce::SettableTooltipClient {
        explicit OutsKey(Panel &p_) : p(p_) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }
        void paint(juce::Graphics &g) override;
        void mouseDown(const juce::MouseEvent &e) override { if (!e.mods.isPopupMenu()) { down = true; repaint(); } }
        void mouseUp(const juce::MouseEvent &e) override;
        void mouseEnter(const juce::MouseEvent &) override { hover = true; repaint(); }
        void mouseExit(const juce::MouseEvent &) override { hover = false; repaint(); }
        Panel &p;
        bool down = false, hover = false, on = false;
    };
    OutsKey outsKey{ *this };
    void toggleOuts();
    swtd::stems::Key stems{proc, proc};
    std::unique_ptr<swtd::drag::Key> dragWav, dragMidi;   /* the pattern dragged out into the DAW */
    std::vector<Control *> controls;
    std::vector<HwButton *> buttons;
    std::vector<Box> boxes;
    struct Print { juce::String text; juce::Rectangle<float> r; float h; bool bold; juce::Justification j; };
    std::vector<Print> prints;                /* the panel's static print */
    struct Scale { juce::Point<float> c; float r; int first; bool data; };
    std::vector<Scale> scales;
    std::vector<juce::Point<float>> jacks, hot;
    Display display;
    Meter meter{ *this };
    int lastTouched = -1;
    juce::uint32 touchedAt = 0, messageAt = 0;
    juce::String msg;
    juce::uint32 lastHits[FB_NINST] = {};
    juce::uint32 flashAt[FB_NINST] = {};
    std::vector<fb_pattern_t> clipboard;
};

} // namespace fb_ui

class FbEditor : public juce::AudioProcessorEditor
{
public:
    explicit FbEditor(FbProcessor &);
    ~FbEditor() override;
    void resized() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0b0b0c)); }
    bool keyPressed(const juce::KeyPress &k) override { return proc.history.key(k); }
    fb_ui::Panel &getPanel() { return panel; }
private:
    FbProcessor &proc;
    juce::SharedResourcePointer<fb_ui::UiResources> resources;
    fb_ui::Panel panel;
    szoom::Driver zoom{ *this, panel, (float)fb_ui::Panel::W, (float)fb_ui::Panel::H, juce::Colour(0xffff3b2a), juce::Colour(0xffe9e8e2) };
    bool ready = false;
    /* tooltips (the control under the mouse: its name and the manual's line) and the ? button (SwtdHelp.h) */
    swtd::Tips tips { this, "mf-franzb-r", kTips };
    swtd::ValueEntry values { this, tips };     /* Cmd/Ctrl-click a control: type its value */
    swtd::HelpButton help { "mf-franzb-r" };
    swtd::SoftWindow softWindow{*this};          /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FbEditor)
};
