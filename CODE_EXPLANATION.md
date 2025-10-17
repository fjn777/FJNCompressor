# FJN Compressor - Kodförklaring och Arkitektur

## 📐 Arkitektur-översikt

FJN Compressor följer JUCE's standard plugin-arkitektur:

```
┌─────────────────────────────────────┐
│     PluginEditor (GUI)              │  ← Visuell presentation
│  - Sliders, Meters, Labels         │
│  - Timer för meter updates (30Hz)   │
└──────────────┬──────────────────────┘
               │ APVTS (Parameter sync)
┌──────────────┴──────────────────────┐
│    PluginProcessor (DSP Logic)      │  ← Audio processing
│  - Compressor, Gain, DryWet        │
│  - Parameter management             │
│  - Metering calculations            │
└──────────────┬──────────────────────┘
               │ Audio callbacks
┌──────────────┴──────────────────────┐
│          DAW / Host                 │  ← Audio system
└─────────────────────────────────────┘
```

---

## 🔧 PluginProcessor.h - Audio Processing Core

### Huvudkomponenter

```cpp
class FJNCompressorAudioProcessor : public juce::AudioProcessor
```

#### 1. **AudioProcessorValueTreeState (APVTS)**
```cpp
juce::AudioProcessorValueTreeState apvts;
```
- **Syfte:** Centraliserad parameter management
- **Fördelar:** 
  - Automatisk synkronisering mellan DSP och GUI
  - State saving/loading (preset management)
  - Undo/redo support
  - Thread-safe parameter access

#### 2. **DSP Components**
```cpp
juce::dsp::Compressor<float> compressor;      // Kompressor
juce::dsp::Gain<float> inputGain;             // Input förstärkning
juce::dsp::Gain<float> outputGain;            // Output förstärkning (makeup)
juce::dsp::DryWetMixer<float> dryWetMixer;    // Mix mellan dry/wet signal
```

**Varför JUCE DSP modules?**
- Professionell implementation
- Optimerad för realtidsprocessing
- Redan testad och stabil

#### 3. **Metering (Thread-Safe)**
```cpp
std::atomic<float> gainReductionDb { 0.0f };
std::atomic<float> inputLevelDb { -100.0f };
std::atomic<float> outputLevelDb { -100.0f };
```
- **`std::atomic`** = Thread-safe utan locks
- Audio thread skriver → GUI thread läser
- Ingen risk för data corruption

---

## 🎛️ PluginProcessor.cpp - Implementation

### Parameter Layout
```cpp
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "threshold",                              // ID (för kod)
        "Threshold",                              // Namn (för GUI)
        juce::NormalisableRange<float>(-60, 0),  // Range
        -10.0f,                                   // Default
        "dB"));                                   // Suffix
}
```

**Parametrar:**
| Parameter | Range | Default | Beskrivning |
|-----------|-------|---------|-------------|
| Threshold | -60 till 0 dB | -10 dB | När kompression aktiveras |
| Ratio | 1:1 till 20:1 | 4:1 | Kompressionsstyrka |
| Attack | 0.1 till 100 ms | 10 ms | Reaktionshastighet |
| Release | 10 till 1000 ms | 100 ms | Släpp-tid |
| Input Gain | -12 till +12 dB | 0 dB | Förstärkning före |
| Makeup Gain | -12 till +12 dB | 0 dB | Förstärkning efter |
| Mix | 0 till 100% | 100% | Dry/Wet blend |

### prepareToPlay - Audio Setup
```cpp
void prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;              // 44100, 48000, etc.
    spec.maximumBlockSize = samplesPerBlock;   // 64, 128, 512, etc.
    spec.numChannels = getTotalNumOutputChannels();
    
    // Initialisera alla DSP komponenter
    compressor.prepare(spec);
    inputGain.prepare(spec);
    outputGain.prepare(spec);
    dryWetMixer.prepare(spec);
}
```
**Anropas:** När plugin startas eller sample rate ändras

### processBlock - Core Audio Processing

```cpp
void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
```

**Steg-för-steg:**

```cpp
// 1. Mät input level
inputLevelDb.store(calculateRMSLevel(buffer));

// 2. Hämta parameter-värden
auto threshold = apvts.getRawParameterValue("threshold")->load();
auto ratio = apvts.getRawParameterValue("ratio")->load();
// ... etc

// 3. Uppdatera kompressor parametrar
compressor.setThreshold(threshold);
compressor.setRatio(ratio);
compressor.setAttack(attack);
compressor.setRelease(release);

// 4. Skapa DSP context
juce::dsp::AudioBlock<float> block(buffer);
juce::dsp::ProcessContextReplacing<float> context(block);

// 5. Spara dry signal för mixing
dryWetMixer.pushDrySamples(block);

// 6. Processing chain
auto preCompLevel = calculateRMSLevel(buffer);  // Före kompression
inputGain.process(context);                     // Input gain
compressor.process(context);                    // Kompression
outputGain.process(context);                    // Makeup gain
auto postCompLevel = calculateRMSLevel(buffer); // Efter kompression

// 7. Beräkna gain reduction
gainReductionDb.store(preCompLevel - postCompLevel);

// 8. Mix dry/wet
dryWetMixer.setWetMixProportion(mix);
dryWetMixer.mixWetSamples(block);

// 9. Mät output level
outputLevelDb.store(calculateRMSLevel(buffer));
```

### RMS Level Calculation
```cpp
float calculateRMSLevel(const juce::AudioBuffer<float>& buffer)
{
    float sumSquared = 0.0f;
    
    // Summera kvadrerade samples från alla kanaler
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* data = buffer.getReadPointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            sumSquared += data[sample] * data[sample];
    }
    
    // RMS = Root Mean Square
    float rms = std::sqrt(sumSquared / totalSamples);
    
    // Konvertera till dB
    return juce::Decibels::gainToDecibels(rms, -100.0f);
}
```

---

## 🎨 PluginEditor.h - GUI Components

### Custom Components

#### 1. **LevelMeter - Vertikal meter**
```cpp
class LevelMeter : public juce::Component
{
    void paint(juce::Graphics& g) override
    {
        // Mappa dB till 0-1 range
        auto level = juce::jmap(levelDb, -60.0f, 0.0f, 0.0f, 1.0f);
        
        // Color coding
        if (level > 0.95f)      // > -3 dB
            color = red;
        else if (level > 0.75f) // > -15 dB
            color = orange;
        else
            color = blue;
        
        // Rita från botten upp
        auto fillHeight = bounds.getHeight() * level;
        g.fillRoundedRectangle(bottomToTop(fillHeight));
    }
};
```

#### 2. **GainReductionMeter - Horisontell meter**
```cpp
class GainReductionMeter : public juce::Component
{
    // Visar hur mycket kompression som appliceras
    // Gradient från blå (lite) till röd (mycket)
    auto reduction = juce::jmap(reductionDb, 0.0f, 20.0f, 0.0f, 1.0f);
    g.setGradientFill(blue → red);
};
```

### Timer Callback - Meter Updates
```cpp
void timerCallback() override
{
    // Anropas 30 gånger per sekund
    inputMeter.setLevel(audioProcessor.getInputLevel());
    outputMeter.setLevel(audioProcessor.getOutputLevel());
    gainReductionMeter.setReduction(audioProcessor.getGainReduction());
}
```

**Varför 30 Hz?**
- Tillräckligt snabbt för smooth animation
- Inte så snabbt att det belastar CPU
- Standard för VU-meters

---

## 🎨 PluginEditor.cpp - GUI Layout

### Layout Structure
```
┌────────────────────────────────────────────────────────┐
│              FJN COMPRESSOR                            │
├────────────────────────────────────────────────────────┤
│  INPUT  │   COMPRESSION        │  OUTPUT  │  METERS   │
│  ─────  │   ───────────────    │  ──────  │  ──────   │
│         │                      │          │           │
│  Input  │  Threshold   Ratio   │  Makeup  │   IN OUT  │
│         │                      │          │   ││ ││   │
│         │  Attack    Release   │   Mix    │   ││ ││   │
│         │                      │          │   ││ ││   │
│         │                      │          │  [GR BAR] │
└────────────────────────────────────────────────────────┘
```

### Slider Configuration
```cpp
auto configureSlider = [](Slider& slider, Label& label, String text)
{
    slider.setSliderStyle(RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(TextBoxBelow);
    slider.setColour(rotaryFill, blue);
    slider.setColour(thumb, white);
};
```

### Color Scheme
```cpp
Background:      #1e1e1e  (Mörk grå)
Panels:          #252525  (Lite ljusare)
Accent:          #4a9eff  (FJN Blå)
Text:            #ffffff  (Vit)
Borders:         #3a3a3a  (Mellangrå)
```

---

## 🔄 Signal Flow

```
Audio Input (från DAW)
    ↓
[Mät Input Level] → inputLevelDb
    ↓
[Input Gain] (adjustable -12 till +12 dB)
    ↓
[Compressor]
  ├─ Threshold: När den triggas
  ├─ Ratio: Hur mycket
  ├─ Attack: Hur snabbt
  └─ Release: Hur länge
    ↓
[Calculate Gain Reduction] → gainReductionDb
    ↓
[Makeup Gain] (kompensera volymförlust)
    ↓
[Dry/Wet Mix] (blend original + processed)
    ↓
[Mät Output Level] → outputLevelDb
    ↓
Audio Output (till DAW)
```

---

## 🧵 Thread Safety

### Audio Thread vs GUI Thread

```
┌──────────────────────┐       ┌──────────────────────┐
│   Audio Thread       │       │    GUI Thread        │
│  (High Priority)     │       │  (Normal Priority)   │
├──────────────────────┤       ├──────────────────────┤
│                      │       │                      │
│  processBlock()      │       │  timerCallback()     │
│     ↓                │       │     ↓                │
│  Calculate meters    │       │  Read meters         │
│     ↓                │       │     ↓                │
│  WRITE atomic vars ──┼──────→│  READ atomic vars    │
│                      │       │     ↓                │
│                      │       │  Update GUI          │
└──────────────────────┘       └──────────────────────┘
```

**Varför atomics?**
- Audio thread FÅR INTE vänta (realtid!)
- GUI thread kan läsa utan att störa audio
- Ingen risk för clicks/dropouts

---

## 📊 DSP Concepts

### Kompression - Hur fungerar det?

```
Output dB
    │
  0 │     ╱
    │    ╱ (1:1 ingen kompression)
    │   ╱
    │  ╱
-20 │ ╱_____ (4:1 kompression startar här)
    │╱    ╱
-40 │    ╱  
    │   ╱
-60 │  ╱
    └─────────────── Input dB
    -60  -40  -20   0
          ↑
      Threshold
```

**Exempel med 4:1 ratio:**
- Input överstiger threshold med 8 dB
- Output överstiger endast med 2 dB (8 ÷ 4)
- Gain Reduction = 6 dB

### Attack & Release

```
Signal Level
    │     ┌──────┐
    │    ╱│      │╲
    │   ╱ │      │ ╲
    │  ╱  │      │  ╲
    │ ╱   │      │   ╲
    └──────────────────→ Time
      ↑   ↑      ↑   ↑
      │   Attack │   Release
      │   (10ms) │   (100ms)
      Signal     Compression
      rises      releases
```

- **Attack:** Hur snabbt kompressorn reagerar
- **Release:** Hur snabbt den släpper

---

## 🚀 Performance Tips

### Optimeringar i koden:

1. **JUCE DSP modules** - Hårdvaru-optimerad
2. **ProcessSpec** - Pre-allokerade buffers
3. **Atomic variables** - Lock-free threading
4. **RMS calculation** - Enkel och snabb
5. **Timer 30Hz** - Lagom för GUI updates

### Minnesanvändning:
- **AudioBuffer:** ~256 samples × 2 channels × 4 bytes = 2 KB
- **Parameters:** 7 × 4 bytes = 28 bytes
- **Total:** Minimal memory footprint

---

## 🎓 JUCE Concepts Explained

### AudioProcessor
Base-klass för alla audio plugins. Hanterar:
- Lifecycle (prepare, process, release)
- State management
- Parameter hosting
- Bus layouts (mono/stereo/surround)

### AudioProcessorEditor
Base-klass för plugin GUI. Hanterar:
- Visual presentation
- User interaction
- Parameter bindings

### AudioProcessorValueTreeState (APVTS)
Binder samman AudioProcessor och Editor:
- Automatisk synkronisering
- State saving/loading
- Undo/redo support

---

## 📚 Nästa steg för vidareutveckling

### Lägg till:
1. **Lookahead** - Se framåt i tid för bättre attack
2. **Sidechain** - Triggra kompression från extern källa
3. **Soft/Hard Knee** - Mjukare övergång vid threshold
4. **Multi-band** - Olika kompression per frekvensband
5. **Presets** - Spara/ladda settings
6. **Oversampling** - Bättre kvalitet, mindre aliasing

---

**Skapad av:** FJN Audio  
**Framework:** JUCE  
**Språk:** C++17  
**Format:** VST3
