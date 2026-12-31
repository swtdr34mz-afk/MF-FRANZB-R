/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (MF FRANZBAER) */
/* The panel as a picture (for the README, the website and checking the look without a DAW):
 *   fb_render out.png [kit number] [scale]                                                                     */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int kit = argc > 2 ? juce::String(argv[2]).getIntValue() : 0;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    {
        FbProcessor proc;
        proc.setCurrentProgram(kit);
        proc.selected.store(I_BD1);
        if (juce::SystemStats::getEnvironmentVariable("FB_OUTS", {}).isNotEmpty()) proc.singleOuts.store(1);
        FbEditor ed(proc);
        auto &panel = ed.getPanel();
        panel.setTransform({});
        panel.refresh();
        auto img = panel.createComponentSnapshot(panel.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
