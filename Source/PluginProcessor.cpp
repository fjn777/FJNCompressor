#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
FJNCompressorAudioProcessor::FJNCompressorAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
#endif
    apvts(*this, nullptr, "Parameters", createParameterLayout())
{
}

FJNCompressorAudioProcessor::~FJNCompressorAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout FJNCompressorAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Threshold (-60 to 0 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "threshold",
        "Threshold",
        juce::NormalisableRange<float>(-60.0f, 0.0f, 0.1f),
        -10.0f,
        "dB"));

    // Ratio (1:1 to 20:1)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "ratio",
        "Ratio",
        juce::NormalisableRange<float>(1.0f, 20.0f, 0.1f),
        2.5f,
        ":1"));

    // Attack (0.1 to 100 ms)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "attack",
        "Attack",
        juce::NormalisableRange<float>(0.1f, 100.0f, 0.1f, 0.3f),
        15.0f,
        "ms"));

    // Release (10 to 1000 ms)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "release",
        "Release",
        juce::NormalisableRange<float>(10.0f, 1000.0f, 1.0f, 0.3f),
        150.0f,
        "ms"));

    // Makeup Gain (-12 to +12 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "makeup",
        "Makeup Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        "dB"));

    // Input Gain (-12 to +12 dB)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "input",
        "Input Gain",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f),
        0.0f,
        "dB"));

    // Dry/Wet Mix (0 to 100%)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "mix",
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f),
        100.0f,
        "%"));

    // Knee (0 to 12 dB) - controls soft vs hard knee
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "knee",
        "Knee",
        juce::NormalisableRange<float>(0.0f, 12.0f, 0.1f),
        6.0f,
        "dB"));

    // Sidechain HPF (20 to 500 Hz)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "scHpf",
        "SC HPF",
        juce::NormalisableRange<float>(20.0f, 500.0f, 1.0f, 0.3f),
        80.0f,
        "Hz"));

    // Look-Ahead (0 to 10 ms)
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        "lookAhead",
        "Look-Ahead",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.1f),
        0.0f,
        "ms"));

    // Detection Mode (0 = Peak, 1 = RMS)
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        "detectionMode",
        "Detection Mode",
        juce::StringArray {"Peak", "RMS"},
        0));

    // Auto Release
    layout.add(std::make_unique<juce::AudioParameterBool>(
        "autoRelease",
        "Auto Release",
        false));

    // Auto Makeup
    layout.add(std::make_unique<juce::AudioParameterBool>(
        "autoMakeup",
        "Auto Makeup",
        false));

    return layout;
}

//==============================================================================
const juce::String FJNCompressorAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool FJNCompressorAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool FJNCompressorAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool FJNCompressorAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double FJNCompressorAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int FJNCompressorAudioProcessor::getNumPrograms()
{
    return 1;
}

int FJNCompressorAudioProcessor::getCurrentProgram()
{
    return 0;
}

void FJNCompressorAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String FJNCompressorAudioProcessor::getProgramName (int index)
{
    return {};
}

void FJNCompressorAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void FJNCompressorAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = getTotalNumOutputChannels();

    compressor.prepare(sampleRate, samplesPerBlock);
    inputGain.prepare(spec);
    outputGain.prepare(spec);
    dryWetMixer.prepare(spec);

    inputGain.reset();
    outputGain.reset();
    dryWetMixer.reset();
    
    // Allocate gain buffer for look-ahead processing
    gainBuffer.resize(samplesPerBlock);
}

void FJNCompressorAudioProcessor::releaseResources()
{
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool FJNCompressorAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void FJNCompressorAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Calculate input level for metering
    inputLevelDb.store(calculateRMSLevel(buffer));

    // Get parameter values
    auto threshold = apvts.getRawParameterValue("threshold")->load();
    auto ratio = apvts.getRawParameterValue("ratio")->load();
    auto attack = apvts.getRawParameterValue("attack")->load();
    auto release = apvts.getRawParameterValue("release")->load();
    auto makeup = apvts.getRawParameterValue("makeup")->load();
    auto input = apvts.getRawParameterValue("input")->load();
    auto mix = apvts.getRawParameterValue("mix")->load() / 100.0f;
    auto knee = apvts.getRawParameterValue("knee")->load();
    auto scHpf = apvts.getRawParameterValue("scHpf")->load();
    auto lookAhead = apvts.getRawParameterValue("lookAhead")->load();
    auto detectionMode = apvts.getRawParameterValue("detectionMode")->load();
    auto autoRelease = apvts.getRawParameterValue("autoRelease")->load() > 0.5f;
    auto autoMakeup = apvts.getRawParameterValue("autoMakeup")->load() > 0.5f;

    // Auto makeup: override manual makeup gain with calculated value
    float effectiveMakeup = makeup;
    if (autoMakeup)
    {
        effectiveMakeup = calculateAutoMakeupGain();
    }

    // Set gain parameters
    inputGain.setGainDecibels(input);
    outputGain.setGainDecibels(effectiveMakeup);

    // Process audio
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);

    // Push dry signal for mixing
    dryWetMixer.pushDrySamples(block);

    // Process with input gain
    inputGain.process(context);
    
    // Set compressor parameters right before processing
    compressor.setThreshold(threshold);
    compressor.setRatio(ratio);
    compressor.setAttack(attack);
    compressor.setRelease(release);
    compressor.setKnee(knee);
    compressor.setHPF(scHpf);
    compressor.setLookAhead(lookAhead);
    compressor.setDetectionMode(detectionMode > 0.5f);
    compressor.setAutoRelease(autoRelease);
    
    // Process compression with look-ahead and all features
    compressor.processLookAhead(buffer, gainBuffer.data());
    
    // Apply calculated gains to all channels
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        float gain = gainBuffer[sample];
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        {
            float currentSample = buffer.getSample(channel, sample);
            buffer.setSample(channel, sample, currentSample * gain);
        }
    }
    
    // Process output gain
    outputGain.process(context);

    // Get actual gain reduction from compressor (accurate measurement)
    auto currentReduction = compressor.getActualGainReductionDb();
    gainReductionDb.store(currentReduction);
    
    // Store in history for graph (circular buffer)
    int writePos = historyWriteIndex.load();
    gainReductionHistory[writePos].store(currentReduction);
    historyWriteIndex.store((writePos + 1) % historySize);
    
    // Smooth average for auto makeup gain (low-pass filter)
    gainReductionSmoothed = gainReductionSmoothed * 0.999f + currentReduction * 0.001f;
    averageGainReduction.store(gainReductionSmoothed);

    // Mix dry and wet signals
    dryWetMixer.setWetMixProportion(mix);
    dryWetMixer.mixWetSamples(block);

    // Calculate output level for metering
    outputLevelDb.store(calculateRMSLevel(buffer));
}

//==============================================================================
bool FJNCompressorAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* FJNCompressorAudioProcessor::createEditor()
{
    return new FJNCompressorAudioProcessorEditor (*this);
}

//==============================================================================
void FJNCompressorAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void FJNCompressorAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

//==============================================================================
float FJNCompressorAudioProcessor::calculateRMSLevel(const juce::AudioBuffer<float>& buffer)
{
    float sumSquared = 0.0f;
    int totalSamples = 0;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
    {
        auto* channelData = buffer.getReadPointer(channel);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            sumSquared += channelData[sample] * channelData[sample];
            ++totalSamples;
        }
    }

    if (totalSamples == 0)
        return -100.0f;

    float rms = std::sqrt(sumSquared / totalSamples);
    float db = juce::Decibels::gainToDecibels(rms, -100.0f);
    return db;
}

//==============================================================================
// Gain Reduction History
//==============================================================================
void FJNCompressorAudioProcessor::getGainReductionHistory(float* buffer, int numSamples) const
{
    int readIndex = historyWriteIndex.load();
    int samplesToRead = juce::jmin(numSamples, historySize);
    
    for (int i = 0; i < samplesToRead; ++i)
    {
        int index = (readIndex - samplesToRead + i + historySize) % historySize;
        buffer[i] = gainReductionHistory[index].load();
    }
}

//==============================================================================
// Auto Makeup Gain Calculation
//==============================================================================
float FJNCompressorAudioProcessor::calculateAutoMakeupGain() const
{
    // Return the average gain reduction to compensate
    // This gives a good approximation of needed makeup gain
    return averageGainReduction.load() * 0.8f; // 80% compensation
}

//==============================================================================
// Preset Management
//==============================================================================
juce::File FJNCompressorAudioProcessor::getPresetsFolder() const
{
    auto userDocsDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    auto presetsFolder = userDocsDir.getChildFile("FJN Audio").getChildFile("FJN Compressor").getChildFile("Presets");
    
    if (!presetsFolder.exists())
        presetsFolder.createDirectory();
    
    return presetsFolder;
}

void FJNCompressorAudioProcessor::savePreset(const juce::String& presetName)
{
    auto presetsFolder = getPresetsFolder();
    auto presetFile = presetsFolder.getChildFile(presetName + ".fxp");
    
    // Get current state
    juce::MemoryBlock memoryBlock;
    getStateInformation(memoryBlock);
    
    // Write to file
    if (presetFile.replaceWithData(memoryBlock.getData(), memoryBlock.getSize()))
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::InfoIcon,
            "Preset Saved",
            "Preset '" + presetName + "' saved successfully!");
    }
}

void FJNCompressorAudioProcessor::loadPreset(const juce::String& presetName)
{
    auto presetsFolder = getPresetsFolder();
    auto presetFile = presetsFolder.getChildFile(presetName + ".fxp");
    
    if (!presetFile.existsAsFile())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Error",
            "Preset '" + presetName + "' not found!");
        return;
    }
    
    // Read file
    juce::MemoryBlock memoryBlock;
    if (presetFile.loadFileAsData(memoryBlock))
    {
        setStateInformation(memoryBlock.getData(), (int)memoryBlock.getSize());
    }
}

juce::StringArray FJNCompressorAudioProcessor::getAvailablePresets() const
{
    juce::StringArray presets;
    auto presetsFolder = getPresetsFolder();
    
    auto files = presetsFolder.findChildFiles(juce::File::findFiles, false, "*.fxp");
    
    for (auto& file : files)
        presets.add(file.getFileNameWithoutExtension());
    
    return presets;
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FJNCompressorAudioProcessor();
}
