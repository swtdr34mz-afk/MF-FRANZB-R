# MF FRANZBAER

An analogue-modelled drum computer by **swtdr34mz**, in the spirit of the MFB Tanzbär: fourteen instruments, each
built like its own circuit (BD1, BD2, SD, RS, CY, OH, HH, CL, CP, three toms that turn into congas, CB, MA), the
hidden CV3 sounds, a 16/32-step sequencer with accents, flams, rolls, shuffle and fills, 64 patterns, 12 kits, and
the hardware's single outs. VST3 for Windows, VST3 / AU for the Mac, VST3 / LV2 for Linux.

![MF FRANZBAER](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/MF-FRANZB-R/releases) → the newest → **FRANZBAER-Windows.zip**,
**FRANZBAER-macOS.zip** or **FRANZBAER-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `MF FRANZBAER.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren,
  in der DAW die Plugins neu einlesen. Hersteller: swtdr34mz.
- **Mac:** Zip entpacken. `MF FRANZBAER.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`, `MF FRANZBAER.component`
  nach `~/Library/Audio/Plug-Ins/Components/` (Logic, Ableton als AU). Beim ersten Start meldet macOS ggf., dass der
  Entwickler nicht verifiziert ist: Systemeinstellungen → Datenschutz & Sicherheit → *Trotzdem öffnen*.
- **Linux:** `tar xzf FRANZBAER-Linux.tar.gz`; `MF FRANZBAER.vst3` nach `~/.vst3/`, `MF FRANZBAER.lv2` nach
  `~/.lv2/` (Bitwig, Reaper, Ardour). `MF FRANZBAER` ist die Standalone-App (JACK oder ALSA).

## Bedienung

Wie am Original: oben die Instrumente, links und rechts die Funktionstasten, unten die 16 Step-Tasten.

- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Rechtsklick:** das Menü der DAW für diesen
  Parameter (MIDI Learn, Automation …).
- **Tooltips:** mit der Maus über einem Regler stehen bleiben: sein Name und eine Zeile, was er tut. Das **?** öffnet das Handbuch und schaltet die Tooltips aus und wieder an (für alle swtdr34mz-Plugins).
- **Instrument-Tasten** (BD1 … MA): wählen das Instrument, dessen Steps die Step-Tasten zeigen, und spielen es an.
  Die LED links daneben zeigt das gewählte Instrument und blinkt kurz bei jedem Schlag.
- **Step-Tasten:** Schritt an/aus für das gewählte Instrument. Das Lauflicht zeigt, wo der Sequencer gerade ist.
- **Acc/Bnd:** die Step-Tasten setzen Akzente (Stärke: ACCENT im EDIT-Feld).
- **Roll/Flame:** jeder Klick auf einen Step schaltet weiter: FLAM → ROLL 2 → ROLL 3 → ROLL 4 → aus.
- **Sound:** die Step-Tasten 3–16 werden Pads für BD1 … MA (Shift-Klick: mit Akzent).
- **Rec/ManTrg:** Live-Aufnahme – was du auf Pads, Instrument-Tasten oder per MIDI spielst, landet auf dem nächsten Step.
- **Fill:** im nächsten Takt spielt einmal der B-Teil (bei den Factory-Pattern ein Break am Ende), dann wieder A.
- **A/B:** die Step-Tasten zeigen Steps 1–16 (A) oder 17–32 (B).
- **Pattern / Bank:** die Step-Tasten wählen das Pattern (1–16) der Bank (A–D: im EDIT-Feld unten rechts). Läuft der
  Sequencer, wechselt es am Ende des Takts (die LED blinkt bis dahin).
- **Play:** startet/stoppt den eigenen Takt (Tempo: **Data/Tempo**). Spielt die DAW, läuft der Sequencer immer mit ihr.
- **Shuffle:** schaltet in 7 Stufen durch (auch als Regler im EDIT-Feld).
- **Select:** die Step-Tasten 3–16 wählen das Instrument, ohne es zu spielen.
- **Master:** Mute-Modus – die Instrument-Tasten schalten ihre Instrumente stumm (LED aus = stumm).
- **Shift**, dann eine Step-Taste: **CV1 Step Length** (danach die letzte Step-Taste antippen), **BD1 AB On/Off**
  (16 ↔ 32 Steps), **BD2 St Patt** (Pattern kopieren), **SD Cl Patt** (Pattern löschen), **RS Set A** (einfügen),
  **HH Dump** (MIDI OUT an/aus), **MTC Sync** (Sequencer-Modus), **CB Man/Step** (Einzelausgänge an/aus – Standard: alles auf dem Hauptausgang), **MA Setup** (Qualität ECO/HIGH).
  Shift + Instrument-Taste: stumm/an.
- **Tom-LEDs** (zwischen den Tom-Reglern): Klick schaltet zwischen Tom und Conga (LED an = Conga).
- **EDIT-Feld unten:** MIXER (Pan und Lautstärke je Instrument), SOUND · CV3 (die versteckten Klangregler der
  CV3-Liste: BD-Verzerrung, SD-Pitch, RS-, CY-, OH-, HH-, CB-Stimmung, Anzahl der Clap-Schläge, Tom-Rauschen,
  Maracas-Länge), MASTER (Accent, Shuffle, Drive, Volume, Pegel-LEDs), KIT · PATTERN (Display, Kits blättern,
  SAVE, SYNC, Bank A–D; ein Klick aufs Display zeigt alle Kits).
- **Einzelausgänge:** in der DAW die Ausgänge BD, SD/RS, HH/CY, CP, TO/CO, CB/CL einschalten – das Instrument geht
  dann dorthin (mit Pan und Pegel, ohne Drive/Volume) statt auf den Hauptausgang.
- **Fenstergröße:** an der Ecke ziehen; sie wird mit dem Projekt gespeichert. Ein Klick auf einen Sektionsnamen
  (BD1, SD, MIXER …) zoomt die Sektion fensterfüllend heran.
- **SAVE** speichert das Kit unter einem Namen (`Dokumente/MF FRANZBAER/Kits`, eine `.fbk` je Kit). Die Pattern
  werden mit dem Projekt gespeichert.

## Handy-Fernbedienung (PHONE)

**PHONE** (rechts neben dem Schriftzug): einschalten, QR-Code mit der Handy-Kamera scannen – Handy und Computer im
selben WLAN. Das Handy zeigt PLAY, das Pattern, FILL, PANIC, Accent und Shuffle, eine Mute-Taste für jedes Instrument,
die 14 Mixer-Fader, Drive / Volume / BD-Dist und die Kits (< >). Keine Pads zum Einspielen: dafür ist WLAN zu ungenau.
Nichts zu installieren; „New link" macht alte Codes ungültig.
Mit EDIT auf dem Handy stellst du dir die Seite selbst zusammen: Regler ausblenden, jeden anderen Regler des Plugins dazuholen, verschieben, umbenennen, Knopf/Fader/Liste wählen und eigene Tabs anlegen. DEFAULT holt die ursprüngliche Seite zurück.

## In die DAW aufnehmen

- **SYNC** (unten rechts, oder Shift + MTC „Sync“) schaltet den Sequencer um: **DAW SYNC** (LED an) läuft mit der DAW,
  **FREE RUN** (LED blinkt) nur mit eigenem Takt über Play, **TRIGGER** (LED aus) schaltet ihn ab – die Sounds werden
  dann nur von MIDI-Noten aus der DAW, den Pads (Sound-Modus) und den Instrument-Tasten gespielt.
- **MIDI OUT** (an ab Werk, Shift + HH „Dump“ schaltet um): jeder Schlag des Sequencers, der Pads und der
  Instrument-Tasten geht als General-MIDI-Note auf Kanal 10 hinaus, Akzente lauter. In der DAW eine MIDI-Spur anlegen,
  deren Eingang der MIDI-Ausgang von MF FRANZBAER ist, aufnehmen – so landen Pattern und Fingerdrumming als Noten in
  der Spur. Noten, die aus der DAW kommen, werden nicht zurückgeschickt.
- Audio aufnehmen geht wie bei jedem Instrument; mit den Einzelausgängen auch jedes Instrument auf eine eigene Spur.

## Pattern in die DAW ziehen (WAV / MIDI)

Unter PHONE sitzen zwei Tasten, **WAV** und **MIDI**. Anfassen und auf eine Spur ziehen (oder auf den Schreibtisch):
WAV ist das gewählte Pattern, wie es gerade klingt (Kit, Mixer, Mutes, Tempo), genau ein Pattern lang und nahtlos
loopbar; MIDI sind seine Schläge als General-MIDI-Drumnoten auf Kanal 10, mit Akzenten. Jeder Drag ist eine neue
Datei im Musik-Ordner unter MF FRANZBAER/Drags.

## MIDI

General-MIDI-Noten (eingehend und ausgehend): BD1 36 (C1) · BD2 35 · SD 38/40 · RS 37 · CP 39 · HH 42/44 · OH 46 · LTC 41/43/45/64 ·
MTC 47/48/63 · HTC 50/62 · CY 49/51/52/55/57/59 · CB 56 · CL 75 · MA 69/70/82. Velocity über 110 spielt einen Akzent.

## The engine

- `dsp/franzbaer.h` — the interface: one `fb_t` per plugin instance (no globals).
- `dsp/franzbaer.c` — the fourteen voices, the bus, the sequencer.
- `dsp/params_data.c`, `dsp/params.c` — the parameters; `dsp/presets.c` — the kits and the factory patterns.

Test it: `cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/*.c -lm && ./demo`

Unofficial and independent: MF FRANZBAER is its own instrument, not made, endorsed or supported by MFB or any other
maker. Fonts: DejaVu Sans Mono (see `fonts/LICENSE-DejaVu.txt`).

License: MPL-2.0.
