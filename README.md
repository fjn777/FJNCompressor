# FJN Compressor - VST3 Plugin

Ett professionellt kompressor-plugin utvecklat av **FJN Audio** med JUCE framework.

![FJN Audio](https://img.shields.io/badge/FJN-Audio-blue)
![VST3](https://img.shields.io/badge/Format-VST3-green)
![Platform](https://img.shields.io/badge/Platform-Windows-lightgrey)

## Features

### Kompressor-parametrar:
- **Threshold** (-60 till 0 dB) - Nivå där kompression börjar
- **Ratio** (1:1 till 20:1) - Kompressionsstyrka
- **Attack** (0.1 till 100 ms) - Hur snabbt kompressorn reagerar
- **Release** (10 till 1000 ms) - Hur snabbt kompressorn släpper
- **Input Gain** (-12 till +12 dB) - Förstärkning innan kompression
- **Makeup Gain** (-12 till +12 dB) - Kompensering för volymförlust

### Tekniska specifikationer:
- ✅ VST3 format
- ✅ Stereo processing
- ✅ Modern JUCE DSP engine
- ✅ Professionell GUI med visuell feedback
- ✅ Parameter automation support
- ✅ State saving/loading

## Systemkrav

### Nödvändigt:
- **Windows 10/11**
- **Visual Studio 2019/2022** med C++ Desktop Development
- **JUCE Framework** (v7.0+)
- **CMake** (3.15+)

### För testning:
- DAW som stödjer VST3 (Reaper, Ableton, FL Studio, etc.)

## Installation & Build

### 1. Klona projektet
```bash
cd C:\Users\Fredrik\CascadeProjects
# Projektet är redan skapat i FJNCompressor mappen
```

### 2. Konfigurera JUCE-sökväg
Öppna `CMakeLists.txt` och uppdatera JUCE-sökvägen:
```cmake
set(JUCE_DIR "C:/JUCE" CACHE PATH "Path to JUCE framework")
```
Ändra till där du installerade JUCE.

### 3. Generera Visual Studio-projekt
```bash
cd C:\Users\Fredrik\CascadeProjects\FJNCompressor
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
```

### 4. Bygg plugin
**Alternativ A - Via Visual Studio:**
1. Öppna `build\FJNCompressor.sln`
2. Välj Release configuration
3. Högerklicka på `FJNCompressor_VST3` → Build

**Alternativ B - Via Command Line:**
```bash
cmake --build . --config Release
```

### 5. Hitta din plugin
Efter build hittar du VST3-filen här:
```
C:\Users\Fredrik\CascadeProjects\FJNCompressor\build\FJNCompressor_artefacts\Release\VST3\FJN Compressor.vst3
```

## Installation i DAW

### Automatisk (om COPY_PLUGIN_AFTER_BUILD fungerar):
Pluginet kopieras automatiskt till:
```
C:\Program Files\Common Files\VST3\FJN Compressor.vst3
```

### Manuell:
1. Kopiera `.vst3` filen till din VST3-mapp
2. Scanna plugins i din DAW
3. Leta efter "FJN Compressor" under kategori "Dynamics"

## Användning

### Basic kompression:
1. Sätt **Threshold** till där du vill att kompression ska börja (-10 till -20 dB är vanligt)
2. Välj **Ratio** (4:1 är en bra start)
3. Justera **Attack** (snabbare för transients, långsammare för smooth kompression)
4. Justera **Release** (anpassa till musikens tempo)
5. Använd **Makeup Gain** för att kompensera volymförlust

### Tips:
- För **vocal**: Ratio 3-4:1, Attack 5-15ms, Release 50-100ms
- För **drum bus**: Ratio 2-3:1, Attack 10-30ms, Release 100-200ms
- För **master**: Ratio 1.5-2:1, Attack 30ms+, Release 100ms+
- För **limiting**: Ratio 10+:1, kort Attack/Release

## Utveckling

### Projektstruktur:
```
FJNCompressor/
├── CMakeLists.txt              # CMake konfiguration
├── Source/
│   ├── PluginProcessor.h       # Audio processor header
│   ├── PluginProcessor.cpp     # DSP implementation
│   ├── PluginEditor.h          # GUI header
│   └── PluginEditor.cpp        # GUI implementation
├── build/                      # Build outputs (genereras)
└── README.md                   # Denna fil
```

### Modifiera parametrar:
Editera `createParameterLayout()` i `PluginProcessor.cpp`

### Anpassa GUI:
Editera `paint()` och `resized()` i `PluginEditor.cpp`

### DSP-processing:
Huvudprocessing sker i `processBlock()` i `PluginProcessor.cpp`

## Troubleshooting

### Problem: "JUCE not found"
**Lösning:** Uppdatera `JUCE_DIR` i CMakeLists.txt till rätt sökväg

### Problem: Build errors med Visual Studio
**Lösning:** 
- Kontrollera att du har "Desktop development with C++" installerat
- Använd Developer Command Prompt for VS

### Problem: Plugin syns inte i DAW
**Lösning:**
- Kontrollera att `.vst3` filen finns i VST3-mappen
- Scanna om plugins i DAW:en
- Starta om DAW:en

### Problem: Ingen ljud
**Lösning:**
- Kontrollera att input/output routing är korrekt
- Testa med Standalone-versionen först
- Öka Input Gain om signalen är svag

## Vidareutveckling

### Möjliga förbättringar:
- [ ] Gain reduction meter
- [ ] Sidechain input
- [ ] Lookahead processing
- [ ] Different compression curves (Soft/Hard knee)
- [ ] Preset management
- [ ] Visual waveform/spectrum analyzer
- [ ] Auto gain compensation
- [ ] Dry/Wet mix kontroll

## Licens & Support

Utvecklat av **FJN Audio**  
© 2025 FJN Audio. Alla rättigheter förbehållna.

---

**Kontakt:** FJN Audio  
**Version:** 1.0.0  
**Build:** VST3
