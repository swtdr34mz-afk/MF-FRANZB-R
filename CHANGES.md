# MF FRANZBAER – changes

The newest first. Pull requests put their notes under "## Unreleased", each point on one line (the notes go into the
Discord post as they are; `[minor]` / `[major]` on a line for a bigger version step, `<!-- no-announce -->` for no
post), and leave VERSION alone. After the merge into main the release is made by itself (auto-release.yml): it
raises the version, renames "## Unreleased" to it, builds the downloads into the release, and the website and the
Discord post follow.

## Unreleased

## 2.0
- **STEMS**: one click and every drum is a WAV of its own, plus the whole mix, all the same length from the first beat on. They land in Documents/swtdr34mz/MF FRANZBAER/Stems <!-- no-announce -->

## 1.9
- New OUTS key at the top right, beside PHONE: one click and every drum goes to its own output, to record or export it alone. Its red lamp shows that it is on. (It was hidden on SHIFT + CB before, that still works.) Switch the plugin's outputs on in your DAW first

## 1.8
- Fix: closing the window while the save dialog is open no longer crashes the DAW <!-- no-announce -->

## 1.7
- In D4WN: every clip in BEAT can get a pattern of its own now. The 16 factory patterns counted as used, so there was none left. Those you changed or play stay as they are <!-- no-announce -->

## 1.6
- Windows: the open window needs less CPU while knobs move, by automation or MIDI. It looks the same as before. <!-- no-announce -->
- While you drag the window's corner one picture is stretched, and drawn sharp again the moment you stop. <!-- no-announce -->

## 1.5
- UNDO and REDO beside the kit keys, for steps, patterns and kit (Ctrl/Cmd + Z, with Shift to go forward). <!-- no-announce -->
- In D4WN, BEAT shows the pattern: the machine adds its accents, flams, rolls, shuffle and fills. <!-- no-announce -->

## 1.4
- The window opens a little smaller the first time, so it fits into small screens and FL Studio's frame. <!-- no-announce -->

## 1.3
- Fix: knobs and the mouse wheel send the DAW one clean automation move each (no stuck touch, no jagged curve); trackpad scrolling no longer races; the phone remote keeps the order of quick moves. <!-- no-announce -->

## 1.2
- Sound closer to the real Tanzbär: all voices measured against a raw sample set of the hardware (Audioreakt's free Tanzbär pack, sent in by Da Bug) and retuned – longer, deeper, rounder kicks, a fuller snare, darker hats and open hat with longer decays, a brighter cymbal, the clave down at its real ~1.3 kHz, a shorter cowbell, crisper maracas and rimshot.
- Panic (all notes off) no longer leaves a tiny thump behind.

## 1.1
- Fix: the window opens again at once - the drawn panel stays ready while the plugin is loaded instead of being drawn anew every time <!-- no-announce -->

## 1.0
- Version 1.0: version numbers are now the same scheme across all plugins. <!-- no-announce -->
- Windows: no longer needs the Visual C++ runtime installed – fixes the plugin not showing up in some DAWs (e.g. Ableton Live on Windows 10). <!-- no-announce -->

## 0.5.21
- Look: the Ko-fi cup has a rim now. <!-- no-announce -->

## 0.5.20
- New: a small Ko-fi button beside the ? (and "Support me on Ko-fi" in its menu). <!-- no-announce -->
- New: the Mac app has its own icon. <!-- no-announce -->
- Fix: built with JUCE 8.0.15 (window under Wine). <!-- no-announce -->

## 0.5.19
- Fix: presets you moved or deleted (e.g. the Legacy folder) no longer come back on the next start or update. <!-- no-announce -->

## 0.5.18
- SWTD Link: in the D4WN DAW the step rack names its lanes after the fourteen instruments and locks their own knobs per lane <!-- no-announce -->

## 0.5.17
- Fix: a fast swipe on the phone remote could crash the DAW; a wrong key from one device no longer locks out your phone. <!-- no-announce -->

## 0.5.16
- Fixed: old hover-tip texts could stay on screen over the panel after the tip faded out (Windows, e.g. Studio One) until the window was resized. <!-- no-announce -->

## 0.5.15
- HiDPI screens (Cubase on Windows at 150 % or 200 %): the window fits the screen, resize corner included <!-- no-announce -->

## 0.5.14
- Your own files (presets, settings) now live together in one main folder, Documents/swtdr34mz/<plugin>, instead of a folder per plugin directly in Documents. An existing folder moves in by itself on the first start. <!-- no-announce -->

## 0.5.13
- New: the manual is now inside the plugin. "?" → Manual opens it right on the panel, no internet needed (Esc or X closes it). The online manual with pictures is still one click away. <!-- no-announce -->

## 0.5.12
- Mac: the standalone app no longer crashes when you press "Bluetooth MIDI" in the Audio/MIDI settings - macOS now asks once for Bluetooth access and Bluetooth MIDI devices work <!-- no-announce -->

## 0.5.11
- Fix: with OUTS: ALL ON MAIN the single outs now stay truly silent (a DAW that sums every out, like Logic, could otherwise hear stray sound there).

## 0.5.10
- New: Cmd/Ctrl-click a knob and type its value (Enter sets it, Esc or a click elsewhere cancels).

## 0.5.9
<!-- no-announce -->
- Mac installer: the VST3 now goes into /Library/Audio/Plug-Ins/VST3/SWTDR34MZ (same as P0RT4L); an older copy right in VST3 is removed, so the DAW does not list it twice.

## 0.5.8
- The display now also shows what you turn on a MIDI controller (MIDI learn) or what host automation moves: name and value, just like turning a knob with the mouse.

## 0.5.7
- Fix: Phone remote times out on some Windows PCs. The QR code could carry the address of Windows' Mobile Hotspot instead of your Wi-Fi. The plugin now picks the Wi-Fi first, and a new Network button in the PHONE panel switches to the next address if your PC has several. (Thanks Mywpmusic for the report!)
- Fix: Fast swipes on the phone remote no longer make a knob jump back and forth on a busy Wi-Fi.

## 0.5.6
- Fix: no sound in Bitwig (and other hosts that switch on every output by themselves) – all instruments now play on the main out by default. The single outs are opt-in: SHIFT + CB (Man/Step) toggles OUTS: SINGLE / ALL ON MAIN, saved with the project.

## 0.5.5
- Fix: the window opens at the size you left it at again. The screen check from the last update shrank it too eagerly; now it only steps in when the window really would not fit on your screen. (Thanks Mywpmusic for the report!)

## 0.5.4
- Fix: the window no longer opens larger than your screen. A fresh install (or a size kept from a bigger screen) now opens at most about 86 % of the screen wide and 78 % high, so the title bar and the resize corner stay in reach - e.g. in Cubase. (Thanks jptoojptoo for the report!)

## 0.5.3
<!-- no-announce -->
- Some kits have new names (same sounds): FRANZ CLASSIC, ELECTRO BOOM, HOUSE PUNCH.

## 0.5.2
- Larger print on the panel, the small print (the keys' second functions, the step numbers) most of all: easier to read, also on a 1080p screen.

## 0.5.1
<!-- no-announce -->
Fix: the phone remote connects at once - a phone browser's spare connections no longer hold it up, so no more scanning the QR code twice. The PHONE panel now says that Windows and the phone each ask once about network access.

## 0.5.0
New: TOOLTIPS. Hold the mouse over any knob, fader or button: its name and one line on what it does (the same words as in the new manual). New: the ? button: it opens the manual, and switches the tooltips off and on again (for all swtdr34mz plugins at once).

## 0.4.0
New: drag the pattern into your DAW. Under PHONE are two keys, WAV and MIDI: grab one and drop it on a track. WAV is the pattern as you hear it (the kit, the mixer, the mutes and the tempo), exactly one pattern long and seamless when looped; MIDI is its hits as General MIDI drum notes on channel 10, with their accents
The dragged files are kept in your Music folder under MF FRANZBAER/Drags

## 0.3.0
New: PHONE REMOTE. Click PHONE beside the name, switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets PLAY, the pattern, FILL, PANIC, Accent and Shuffle, a mute for every instrument, the 14 mixer faders, Drive / Volume and the kits - nothing to install. Windows may ask once about network access: allow it for private networks.
New: your own phone page: tap EDIT on the phone to choose what is on it - hide controls, add any other control of the plugin, move and rename them, pick knob, fader or list and make your own tabs. Saved on this computer; DEFAULT brings the original page back.

## 0.2.2
<!-- no-announce -->
New: a Mac installer (.pkg). Double-click it and the VST3, the AU and the standalone app go into the right folders - no copying and no Terminal (xattr) step any more. The first time, macOS asks once: System Settings -> Privacy & Security -> Open Anyway. Under Customize you can leave parts out.
Based on the installer Adrian Dantas (github.com/adriandantas) built for HYDRATE - thank you!

## 0.2.1
- Larger print on the panel and in the CV3 list, easier to read (users found it too small).

## 0.2.0
- New: record the drums straight into your DAW. MIDI OUT sends every hit of the sequencer, the pads and the instrument buttons as General MIDI drum notes on channel 10 (BD1 36, SD 38, HH 42 ...), accents as louder notes - route the plugin's MIDI out to a MIDI track and record your patterns or your finger drumming as notes.
- New: the sequencer's mode (the SYNC button, or Shift + MTC "Sync"): DAW SYNC runs with the DAW, FREE RUN only on its own clock (Play), TRIGGER switches the sequencer off - the sounds are played only by MIDI notes from the DAW, the pads and the instrument buttons.
- A click on the display opens all kits as a menu.
- The window opens as large as your screen allows the first time, and keeps its size after that.
- The downloads carry their version in the file name (FRANZBAER-0.2.0-Windows.zip), and the DAW shows the plugin's version.
- QUALITY (the oscillators' band-limiting) moved to Shift + MA "Setup", MIDI OUT on/off is Shift + HH "Dump".

## 0.1.0
- First version: an analogue-modelled drum computer in the spirit of the MFB Tanzbär with 14 instruments - BD1 (Attack, Decay, Pitch, Tune, Noise, Filter), BD2, SD with two tuned oscillators and snares, RS, CY, OH, HH, CL, CP, three toms that switch to congas, CB and MA - plus the hidden CV3 sounds (BD Dist, SD Pitch, RS/CY/OH/HH/CB Tune, CP Trig, TT Noise, MA Decay).
- The sequencer: 64 patterns (4 banks), 16 or 32 steps (A/B), accents, flams, rolls of 2, 3 or 4, shuffle, fill, live recording, pattern changes at the end of the bar; follows the DAW or runs on its own (Play, Data/Tempo).
- 12 kits (TANZ CLASSIC, HARD TECHNO, 808 BOOM, 909 PUNCH, EBM BAER, MINIMAL CLICK, ELECTRO 83, INDUSTRIAL, DUB TECHNO, CONGA RAVE, LOFI DUST, ACID HOUSE) and 16 factory patterns from techno to boom bap, each with its own fill.
- The panel in ground grey aluminium after the hardware - oak cheeks, the sockets behind the top edge, large knobs on their 0..6 scales, red LEDs - lit pixel by pixel by one lamp (its reflection drawn out along the grinding, only here and there), with fingerprints, dust and the wear of a machine that gets played, and a charcoal EDIT strip under it: mixer with level and pan per instrument, the CV3 sounds, master drive and volume, a dot-matrix display.
- The hardware's single outs (BD, SD/RS, HH/CY, CP, TO/CO, CB/CL) as extra outputs in the DAW; the instruments on their General MIDI notes; right-click on any control for MIDI learn.
- VST3 for Windows, VST3 / AU / Standalone for the Mac, VST3 / LV2 / Standalone for Linux.
