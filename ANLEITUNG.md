# TriMoog 6 – VST3 für FL Studio

Ein eigener polyphoner Analog-Synth im Geiste der Memorymoog-Architektur
(6 Stimmen, 3 Oszillatoren pro Stimme, Moog-Ladderfilter, 2 Hüllkurven, LFO, Glide, Drift, Chorus).
Kein Code, keine Grafik und keine Presets von Arturia.

## VST3 bauen lassen (ohne Visual Studio)

1. Kostenloses Konto auf github.com erstellen.
2. Neues Repository anlegen (Name egal, "Private" ist okay).
3. Den entpackten Inhalt dieses Ordners hochladen:
   "Add file" > "Upload files", alle Dateien und Ordner (auch `.github`) hineinziehen, "Commit changes".
4. Oben auf "Actions" klicken. Der Build startet automatisch
   (sonst: "Build VST3" > "Run workflow"). Dauer ca. 10 bis 15 Minuten.
5. Fertigen Lauf öffnen, unten unter "Artifacts" **TriMoog6-VST3** herunterladen und entpacken.

## In FL Studio einbinden

1. Den Ordner/die Datei `TriMoog 6.vst3` nach
   `C:\Program Files\Common Files\VST3` kopieren.
2. FL Studio: Options > Manage plugins > "Find installed plugins" (Verify plugins).
3. Im Browser unter Plugin database > Installed > Generators > VST3 erscheint **TriMoog 6**.

## Hinweis zur Lizenz

JUCE ist für private, nicht-kommerzielle Nutzung kostenlos. Für Verkauf oder
Weitergabe des Plugins gelten die JUCE-Lizenzbedingungen (GPL bzw. kostenpflichtige Lizenz).
