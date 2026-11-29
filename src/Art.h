/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The panel's materials, drawn once and kept as images (at 2x: sharp when the window is scaled up): the oiled oak
 * cheeks, the case's back with its sockets, the black powder-coated face, the knobs, the buttons' caps, the jacks.
 * One lamp lights it all, above and a little left of the player: its reflection shows only where a surface faces it
 * (a knob's dome, a cap, the varnish), stronger near it and fading away from it, as a real lamp's does. */
#pragma once
#include <juce_graphics/juce_graphics.h>

namespace fb_art {

constexpr float SCALE = 2.0f;                 /* the images' pixels per panel unit */

/* the lamp, in panel units (set once by the panel: its size) */
void setLamp(juce::Point<float> lamp, float reach);
float lampAt(juce::Point<float> p);           /* how much of the lamp a glossy spot at p catches: 0 .. 1 */
juce::Point<float> lampDir(juce::Point<float> p);   /* the direction to the lamp, seen from p (unit) */

juce::Image woodCheek(int w, int h, bool right, juce::Point<float> origin);
juce::Image face(int w, int h, juce::uint32 seed);   /* black powder coat, the light falling off */
void rearStrip(juce::Graphics &g, juce::Rectangle<float> r);   /* the case's top edge and the sockets behind it */
void rearJack(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 v);
void rearSwitch(juce::Graphics &g, juce::Point<float> c);
void rearMidi(juce::Graphics &g, juce::Point<float> c, float r);
/* life on a played panel: dust, smudges, fingerprints, fine scratches, worn print - laid on the face under the
 * controls; the spots the fingers go (hot) get the smudges */
void grime(juce::Graphics &g, juce::Rectangle<float> area, const std::vector<juce::Point<float>> &hot, juce::uint32 seed);

/* a knob: its body (without the pointer) and its gloss (over the pointer); each variant its own */
struct KnobImages { juce::Image body, gloss; };
KnobImages knob(float d, juce::Point<float> at, juce::uint32 variant);
juce::Image buttonCap(float d, juce::Point<float> at, juce::uint32 variant);
void jack(juce::Graphics &g, juce::Point<float> c, float r, juce::uint32 v);   /* a 3.5 mm socket on the face */
juce::Image faderCap(juce::Point<float> at, juce::uint32 variant);           /* 30 x 18 (+ shadow) */
void led(juce::Graphics &g, juce::Point<float> c, float r, float on, juce::Colour col);
void screw(juce::Graphics &g, juce::Point<float> c, float r, float angle);
void releaseCaches();

} // namespace fb_art
