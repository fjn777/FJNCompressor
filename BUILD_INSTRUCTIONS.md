# FJN Compressor - Bygginstruktioner

Det finns **två sätt** att bygga FJN Compressor:

---

## Metod 1: Projucer (Enklast, Rekommenderat för nybörjare)

### Steg 1: Öppna Projucer
```powershell
C:\JUCE\extras\Projucer\Builds\VisualStudio2022\x64\Debug\App\Projucer.exe
```
*Om Projucer inte är byggd, måste du först bygga den från Visual Studio projektet i den mappen.*

### Steg 2: Öppna projektet
- I Projucer: File → Open → Välj `FJNCompressor.jucer`

### Steg 3: Kontrollera inställningar
- Kontrollera att module paths pekar på `C:\JUCE\modules`
- Spara projektet (Ctrl+S)

### Steg 4: Exportera till Visual Studio
- Klicka på "Save and Open in IDE" knappen

### Steg 5: Bygg i Visual Studio
- Välj "Release" configuration (dropdown uppe till vänster)
- Högerklicka på "FJN Compressor_VST3" → Build
- Eller tryck F7 för att bygga allt

### Steg 6: Hitta din plugin
```
Builds\VisualStudio2022\x64\Release\VST3\FJN Compressor.vst3
```

---

## Metod 2: CMake (Modern, för avancerade användare)

### Steg 1: Installera CMake
Ladda ner från: https://cmake.org/download/
- Välj "Windows x64 Installer"
- Markera "Add CMake to system PATH" under installation

### Steg 2: Generera projektet
```powershell
cd C:\Users\Fredrik\CascadeProjects\FJNCompressor
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022"
```

### Steg 3: Bygg
**Alternativ A - Command line:**
```powershell
cmake --build . --config Release
```

**Alternativ B - Visual Studio:**
- Öppna `build\FJNCompressor.sln`
- Välj Release configuration
- Build Solution (F7)

### Steg 4: Hitta din plugin
```
build\FJNCompressor_artefacts\Release\VST3\FJN Compressor.vst3
```

---

## Efter Build

### Installera VST3 i DAW
Kopiera `.vst3` filen till:
```
C:\Program Files\Common Files\VST3\
```

### Testa Standalone först
Kör standalone-versionen för att testa utan DAW:
- **Projucer:** `Builds\VisualStudio2022\x64\Release\Standalone Plugin\FJN Compressor.exe`
- **CMake:** `build\FJNCompressor_artefacts\Release\Standalone\FJN Compressor.exe`

---

## Felsökning

### "Projucer.exe finns inte"
Bygg Projucer först:
1. Öppna `C:\JUCE\extras\Projucer\Builds\VisualStudio2022\Projucer.sln`
2. Build solution (F7)

### "CMake not found"
- Installera CMake från cmake.org
- Starta om PowerShell efter installation

### "JUCE modules not found"
- Kontrollera att `C:\JUCE\modules` existerar
- Uppdatera paths i Projucer eller CMakeLists.txt

### Build errors
- Kontrollera att Visual Studio har "Desktop development with C++" workload
- Använd Visual Studio 2019 eller 2022
- Kör från "Developer Command Prompt for VS 2022"

---

## Vilket sätt ska jag välja?

| Metod | Fördelar | Nackdelar |
|-------|----------|-----------|
| **Projucer** | ✅ GUI verktyg<br>✅ Enklare för nybörjare<br>✅ JUCE's standard metod | ❌ Kräver Projucer build först |
| **CMake** | ✅ Modern build system<br>✅ Bättre för CI/CD<br>✅ Command-line workflow | ❌ Kräver CMake installation<br>❌ Mer komplext |

**Rekommendation:** Börja med **Projucer** om du är ny, använd **CMake** om du är bekväm med command-line verktyg.
