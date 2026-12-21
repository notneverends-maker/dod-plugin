# DÖD – rå black metal-förstärkare för gitarr & bas

AU / VST3 / Standalone-plugin byggd med JUCE.

![DÖD](demo/dod_gui.png)

## Signalkedja

```
Input → Noise gate → Tight (HPF 24 dB/okt) → Boost → FÖRSTÄRKARE (3 steg, 4x översamplat)
      → Tonstack (Bas/Mellan/Diskant/Presence) → KABINETT (filter eller IR) → Output
      → Mix (torr/blöt) → Rå delay → Kall reverb
```

**Bas-läge:** signalen delas med en Linkwitz-Riley-crossover. Botten under crossover-frekvensen
går ren förbi förstärkaren (fasrätt fördröjd) och blandas med den distade toppen. Då behåller basen
sin kraft även med mycket dist.

## Förstärkare

| Modell | Karaktär |
|---|---|
| Svart rör (hi-gain) | Standard. Asymmetriskt rörsteg → tajt mellansteg → fräsigt slutsteg |
| Brittiskt rör | Mindre gain, mer mellanregister och mer rör |
| Transistor | Hård klippning, skarp och fräsig. Billig solid state |
| Fuzzpedal | Ullig, asymmetrisk fuzz. Tjock och dov |
| Övningsförstärkare | Liten, burkig och lo-fi |
| Distpedal i mixern | Pedal direkt i mixern utan förstärkare. Maximalt rakbladsfräs |
| Ren (clean) | Ingen dist. Bara lite rörvärme i topparna, för intron och ambient-partier |

## Kabinett / impulssvar

- **Av**: ingen kabinettsimulering, för att använda en extern IR-laddare.
- **Filtermodell**: lätt filtermodell som följer RÅ-ratten.
- **8 inbyggda IR:er** som genereras i koden: 4x12 Stängd V, 4x12 Stängd Mörk, 2x12 Öppen,
  1x12 Kombo, 1x8 Övningsförstärkare, Kassettdemo, Bas 8x10, Bas 1x15.
- **Egen IR**: klicka **LADDA IR** och välj en WAV/AIFF. Sökvägen sparas i projektet.

## Rattar

| Ratt | Vad den gör |
|---|---|
| INPUT | Ingångsnivå in i gate och förstärkare |
| GATE / RELEASE | Tröskel för noise gate (vrid helt vänster = av) och hur snabbt den stänger |
| TIGHT | Högpass före disten. Högre ger tajtare palm mutes och mindre gröt |
| BOOST | Mellanregisterpuckel före förstärkaren, som en screamer-pedal |
| DRIVE | Gain |
| **RÅ** | Hur rått det låter. Öppnar topparna och tunnar ut mellanstegen. Gör det mer fräsigt och mindre polerat |
| BAS / MELLAN / MELLAN HZ / DISKANT / PRESENCE | Tonkontroller |
| CROSSOVER / REN BOTTEN | Bara i bas-läge: var botten delas av och hur mycket ren botten som blandas in |
| MIX | Torr/blöt för hela förstärkaren, för parallell dist |
| DELAY TID / FEEDBACK / DELAY MIX | Bandeko-liknande delay. Varje upprepning blir mörkare och smutsigare och svajar lite |
| REVERB / MÖRKER / REVERB MIX | Kall reverb. MÖRKER dämpar diskanten i svansen |

## Presets

Presets inspirerade av klassiska black metal-skivor. Det är egna tolkningar av soundet och har
ingen koppling till banden. Alla har samma upplevda ljudstyrka (cirka −19 dBFS RMS).

| Preset | Inspirerat av |
|---|---|
| Grym och rå | Standard |
| Philosophy | Burzum – *Filosofem* |
| Lyset | Burzum – *Hvis lyset tar oss* |
| Transylvania | Darkthrone – *Transilvanian Hunger* |
| Northern Blaze | Darkthrone – *A Blaze in the Northern Sky* |
| Funeral Moon | Darkthrone – *Under a Funeral Moon* |
| Mysteriis | Mayhem – *De Mysteriis Dom Sathanas* |
| Leipzig | Mayhem – *Live in Leipzig* |
| Nightside | Emperor – *In the Nightside Eclipse* |
| Pentagram | Gorgoroth – *Pentagram* |
| Black Mark | Bathory – *Under the Sign of the Black Mark* |
| Northern Battles | Immortal – *Battles in the North* |
| Panzer | Marduk – *Panzer Division Marduk* |
| Funeral | Funeral Mist – *Maranatha* |
| Salvation | Funeral Mist – *Salvation* |
| Chaos Magic | Dissection – *Storm of the Light's Bane* |
| Bergtatt | Ulver – *Bergtatt* |
| Lawless | Watain – *Lawless Darkness* |
| Nattestid | Taake – *Nattestid ser porten vid* |
| Exercises | Mgła – *Exercises in Futility* |
| Void | Craft – *Void* |
| Draco | Ondskapt – *Draco Sit Mihi Dux* |
| Nightwing | Marduk – *Nightwing* |
| Black Arts | Dark Funeral – *The Secrets of the Black Arts* |
| Ren: Kall natt | Ambient clean med lång delay och stor reverb |
| Ren: Kveldssanger | Ulver – *Kveldssanger* |
| Ren: Dyster arpeggio | Clean-intron i stil med Dissection och Mgła |
| Ren: Rundgang | Burzum – *Rundgang um die transzendentale Säule der Singularität* |
| Lätt knaster | Nästan ren med lite rörknaster |
| Bas: Kall | Allround black metal-bas |
| Bas: Philosophy | Burzum-inspirerad fuzzbas |
| Bas: Transylvania | Darkthrone-inspirerat skrammel |
| Bas: Mysteriis | Mayhem-inspirerad klangig bas |
| Bas: Funeral | Funeral Mist-inspirerat grus |
| Bas: Ren | Ren bas för lugna partier |

Ändra eller lägg till presets i `Source/PluginProcessor.cpp` (funktionen `presets()`).

## Bygga AU på Mac

Krav: Xcode (eller Command Line Tools) och CMake (`brew install cmake`).

```bash
cd Dod
cmake -B build -DCMAKE_BUILD_TYPE=Release        # hämtar JUCE automatiskt om JUCE/ saknas
cmake --build build --config Release -j8
```

Pluginen kopieras automatiskt till:
- AU: `~/Library/Audio/Plug-Ins/Components/Död.component`
- VST3: `~/Library/Audio/Plug-Ins/VST3/Död.vst3`

Starta om din DAW (Logic, GarageBand, Ableton …). I Logic kan du behöva köra
*Plug-in Manager → Reset & Rescan*. Kontrollera AU:n med `auval -v aufx Dod1 Ddau`.

Bygget blir en universal binary (Apple Silicon + Intel). Pluginen är osignerad. Om macOS
blockerar den kan du köra:
`xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Död.component`

Du kan också bygga i molnet: `.github/workflows/build-mac.yml` bygger AU + VST3 på GitHub
Actions när du pushar repot. Färdiga filer finns under *Artifacts*.

## Offline-test

```bash
cmake -B build -DDOD_BUILD_TEST=ON && cmake --build build --target DodRender
./build/DodRender_artefacts/Release/DodRender demo
```

Testet syntetiserar ett tremolo-plockat riff och kör det genom alla presets. Det skriver WAV-filer,
kontrollerar NaN, nivåer och gate och tar en skärmbild av GUI:t.
