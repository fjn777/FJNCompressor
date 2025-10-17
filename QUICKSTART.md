# FJN Compressor - Quick Start Guide

## Snabbstart för att bygga pluginet

### Steg 1: Kontrollera JUCE installation
Kontrollera att JUCE är installerat, t.ex. i `C:\JUCE`

### Steg 2: Uppdatera CMakeLists.txt
Öppna `CMakeLists.txt` och ändra denna rad till din JUCE-sökväg:
```cmake
set(JUCE_DIR "C:/JUCE" CACHE PATH "Path to JUCE framework")
```

### Steg 3: Generera projekt (Kör i PowerShell)
```powershell
cd C:\Users\Fredrik\CascadeProjects\FJNCompressor
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
```

### Steg 4: Bygg
```powershell
cmake --build . --config Release
```

### Steg 5: Hitta din VST3
Pluginet finns i:
```
build\FJNCompressor_artefacts\Release\VST3\FJN Compressor.vst3
```

### Steg 6: Installera i DAW
Kopiera `.vst3` filen till:
```
C:\Program Files\Common Files\VST3\
```

## Alternativ: Öppna i Visual Studio
1. Efter CMake-generering, öppna: `build\FJNCompressor.sln`
2. Välj "Release" configuration
3. Högerklicka "FJNCompressor_VST3" → Build
4. Kör "FJNCompressor_Standalone" för att testa direkt

## Test Standalone (utan DAW)
Bygg och kör "FJNCompressor_Standalone" target för att testa utan DAW.

## Felsökning
- **JUCE not found**: Kontrollera JUCE_DIR i CMakeLists.txt
- **CMake error**: Kör från Developer Command Prompt for VS 2022
- **Build error**: Kontrollera att Visual Studio har C++ workload

---
Lycka till! 🎵
