#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

//==============================================================================
class FJNCompressorAudioProcessor : public juce::AudioProcessor
{
public:
    //==============================================================================
    FJNCompressorAudioProcessor();
    ~FJNCompressorAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    
    // Metering - thread-safe access for GUI
    float getGainReduction() const { return gainReductionDb.load(); }
    float getInputLevel() const { return inputLevelDb.load(); }
    float getOutputLevel() const { return outputLevelDb.load(); }
    float getAdaptiveReleaseTime() const { return compressor.getCurrentReleaseTime(); }
    float getDetectionLevel() const { return compressor.getDetectionLevelDb(); }
    
    // Gain reduction history (for graph)
    static constexpr int historySize = 256;
    void getGainReductionHistory(float* buffer, int numSamples) const;
    
    // Preset management
    void savePreset(const juce::String& presetName);
    void loadPreset(const juce::String& presetName);
    juce::StringArray getAvailablePresets() const;
    juce::File getPresetsFolder() const;
    
    // Auto makeup gain
    float calculateAutoMakeupGain() const;

private:
    //==============================================================================
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    // Custom soft-knee compressor with advanced features
    class SoftKneeCompressor
    {
    public:
        void prepare(double sampleRate, int maxBlockSize)
        {
            this->sampleRate = sampleRate;
            envelopeFilter = 0.0f;
            
            // Prepare look-ahead delay buffer
            lookAheadBuffer.setSize(2, maxBlockSize + 1024);
            lookAheadBuffer.clear();
            lookAheadWritePos = 0;
            
            // Prepare HPF for sidechain
            hpfCoeff = 0.0f;
            hpfState[0] = hpfState[1] = 0.0f;
            
            // RMS buffer for averaging
            rmsBuffer.clear();
            rmsBuffer.resize(64, 0.0f);
            rmsBufferPos = 0;
        }
        
        void setThreshold(float newThreshold) { threshold = newThreshold; }
        void setRatio(float newRatio) { ratio = newRatio; }
        void setKnee(float newKnee) { knee = newKnee; }
        void setAttack(float attackMs) 
        { 
            attackCoeff = std::exp(-1.0f / (attackMs * 0.001f * sampleRate)); 
        }
        void setRelease(float releaseMs) 
        { 
            releaseCoeff = std::exp(-1.0f / (releaseMs * 0.001f * sampleRate));
            manualRelease = releaseMs;
        }
        void setHPF(float freqHz)
        {
            // Simple one-pole HPF for sidechain
            hpfCoeff = std::exp(-juce::MathConstants<float>::twoPi * freqHz / sampleRate);
        }
        void setLookAhead(float ms)
        {
            lookAheadSamples = static_cast<int>(ms * 0.001f * sampleRate);
        }
        void setDetectionMode(bool useRMS) { isRMS = useRMS; }
        void setAutoRelease(bool enable) { autoRelease = enable; }
        
        // Get current adaptive release time for display
        float getCurrentReleaseTime() const 
        { 
            return currentAdaptiveRelease; 
        }
        
        // Get current detection level in dB for debugging
        float getDetectionLevelDb() const 
        { 
            return lastDetectionLevelDb; 
        }
        
        // Get actual gain reduction in dB for metering
        float getActualGainReductionDb() const 
        { 
            return lastGainReductionDb; 
        }
        
        // Process look-ahead buffer and calculate gain
        void processLookAhead(juce::AudioBuffer<float>& buffer, float* gains)
        {
            int numSamples = buffer.getNumSamples();
            int numChannels = buffer.getNumChannels();
            
            for (int sample = 0; sample < numSamples; ++sample)
            {
                // Store current samples in look-ahead buffer
                for (int ch = 0; ch < numChannels; ++ch)
                {
                    lookAheadBuffer.setSample(ch, lookAheadWritePos, 
                                             buffer.getSample(ch, sample));
                }
                
                // Calculate detection level from look-ahead position
                int readPos = (lookAheadWritePos - lookAheadSamples + lookAheadBuffer.getNumSamples()) 
                              % lookAheadBuffer.getNumSamples();
                
                float detectionLevel = 0.0f;
                
                if (isRMS)
                {
                    // RMS detection
                    float sumSquares = 0.0f;
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        float samp = lookAheadBuffer.getSample(ch, readPos);
                        // Use raw signal for detection (HPF temporarily bypassed)
                        sumSquares += samp * samp;
                    }
                    rmsBuffer[rmsBufferPos] = sumSquares / numChannels;
                    rmsBufferPos = (rmsBufferPos + 1) % rmsBuffer.size();
                    
                    float rmsSum = 0.0f;
                    for (float val : rmsBuffer)
                        rmsSum += val;
                    detectionLevel = std::sqrt(rmsSum / rmsBuffer.size());
                }
                else
                {
                    // Peak detection
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        float samp = lookAheadBuffer.getSample(ch, readPos);
                        // Use raw signal for detection (HPF temporarily bypassed)
                        detectionLevel = juce::jmax(detectionLevel, std::abs(samp));
                    }
                }
                
                gains[sample] = calculateGainReduction(detectionLevel);
                
                lookAheadWritePos = (lookAheadWritePos + 1) % lookAheadBuffer.getNumSamples();
            }
        }
        
        // Calculate gain reduction
        float calculateGainReduction(float detectionLevel)
        {
            // Calculate input level in dB
            float inputLevel = juce::Decibels::gainToDecibels(juce::jmax(detectionLevel, 1e-6f));
            
            // Auto-release: adapt release time based on input dynamics
            float currentReleaseCoeff = releaseCoeff;
            currentAdaptiveRelease = manualRelease; // Default to manual release
            
            if (autoRelease)
            {
                float delta = inputLevel - envelopeFilter;
                if (delta < 0.0f)  // Signal is dropping
                {
                    // Faster release for quick drops, slower for sustained
                    float adaptiveFactor = juce::jmap(juce::jlimit(0.0f, 20.0f, std::abs(delta)), 0.0f, 20.0f, 3.0f, 0.5f);
                    currentAdaptiveRelease = juce::jmax(10.0f, manualRelease * adaptiveFactor);
                    currentReleaseCoeff = std::exp(-1.0f / (currentAdaptiveRelease * 0.001f * sampleRate));
                }
            }
            
            // Apply envelope follower with ballistics (attack on rising, release on falling)
            if (inputLevel > envelopeFilter)
                envelopeFilter = attackCoeff * envelopeFilter + (1.0f - attackCoeff) * inputLevel;
            else
                envelopeFilter = currentReleaseCoeff * envelopeFilter + (1.0f - currentReleaseCoeff) * inputLevel;
            
            // Store envelope level in dB for debugging display
            float envelopeDb = juce::Decibels::gainToDecibels(juce::jmax(envelopeFilter, 1e-6f));
            lastDetectionLevelDb = envelopeDb;
            
            // Hard knee compression (simplified for testing)
            float overThreshold = envelopeDb - threshold;
            float gainReduction = 0.0f;
            
            if (overThreshold > 0.0f)
            {
                // Linear compression above threshold
                float slope = (1.0f / ratio - 1.0f);  // Should be -0.6 for 2.5:1
                gainReduction = slope * overThreshold;
            }
            
            // Convert to gain directly (no extra smoothing - attack/release handles it)
            float targetGain = juce::Decibels::decibelsToGain(gainReduction);
            
            // Store actual gain reduction in dB 
            lastGainReductionDb = std::abs(gainReduction);
            
            return targetGain;
        }
        
    private:
        float threshold = -10.0f;
        float ratio = 2.5f;
        float knee = 6.0f;
        float attackCoeff = 0.0f;
        float releaseCoeff = 0.0f;
        float manualRelease = 150.0f;
        float envelopeFilter = 0.0f;
        double sampleRate = 44100.0;
        
        // Look-ahead
        juce::AudioBuffer<float> lookAheadBuffer;
        int lookAheadWritePos = 0;
        int lookAheadSamples = 0;
        
        // Sidechain HPF
        float hpfCoeff = 0.0f;
        float hpfState[2] = {0.0f, 0.0f};
        
        // Detection mode
        bool isRMS = false;
        std::vector<float> rmsBuffer;
        int rmsBufferPos = 0;
        
        // Auto-release
        bool autoRelease = false;
        mutable float currentAdaptiveRelease = 150.0f;
        
        // Detection level for debugging
        mutable float lastDetectionLevelDb = -100.0f;
        
        // Actual gain reduction in dB for accurate metering
        mutable float lastGainReductionDb = 0.0f;
    };
    
    // DSP components
    SoftKneeCompressor compressor;
    juce::dsp::Gain<float> inputGain;
    juce::dsp::Gain<float> outputGain;
    juce::dsp::DryWetMixer<float> dryWetMixer;
    
    // Metering values (atomic for thread safety)
    std::atomic<float> gainReductionDb { 0.0f };
    std::atomic<float> inputLevelDb { -100.0f };
    std::atomic<float> outputLevelDb { -100.0f };
    
    // Gain reduction history (circular buffer)
    std::array<std::atomic<float>, historySize> gainReductionHistory;
    std::atomic<int> historyWriteIndex { 0 };
    
    // Auto makeup gain tracking
    std::atomic<float> averageGainReduction { 0.0f };
    float gainReductionSmoothed = 0.0f;
    
    // Gain buffer for look-ahead processing
    std::vector<float> gainBuffer;
    
    // Helper function for RMS calculation
    float calculateRMSLevel(const juce::AudioBuffer<float>& buffer);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FJNCompressorAudioProcessor)
};
