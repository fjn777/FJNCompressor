#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

//==============================================================================
class FJNCompressorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    FJNCompressorAudioProcessorEditor (FJNCompressorAudioProcessor&);
    ~FJNCompressorAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    FJNCompressorAudioProcessor& audioProcessor;
    
    // Custom meter component with ballistics
    class LevelMeter : public juce::Component
    {
    public:
        LevelMeter()
        {
            // Ballistics: fast attack (100ms), slower release (300ms)
            attackCoeff = std::exp(-1.0f / (0.1f * 30.0f)); // 30 Hz update rate
            releaseCoeff = std::exp(-1.0f / (0.3f * 30.0f));
        }
        
        void paint(juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();
            
            // Background
            g.setColour(juce::Colour(0xff1a1a1a));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            // Border
            g.setColour(juce::Colour(0xff3a3a3a));
            g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
            
            // Meter fill (using smoothed value)
            auto level = juce::jmap(smoothedLevelDb, -60.0f, 0.0f, 0.0f, 1.0f);
            level = juce::jlimit(0.0f, 1.0f, level);
            
            if (level > 0.0f)
            {
                auto fillHeight = bounds.getHeight() * level;
                auto fillBounds = bounds.withTop(bounds.getBottom() - fillHeight).reduced(2.0f);
                
                // Color gradient based on level
                juce::Colour meterColor;
                if (level > 0.95f)
                    meterColor = juce::Colours::red;
                else if (level > 0.75f)
                    meterColor = juce::Colours::orange;
                else
                    meterColor = juce::Colour(0xff4a9eff);
                
                g.setColour(meterColor);
                g.fillRoundedRectangle(fillBounds, 2.0f);
            }
        }
        
        void setLevel(float newLevelDb)
        {
            // Apply ballistics: fast attack, slow release
            if (newLevelDb > smoothedLevelDb)
                smoothedLevelDb = newLevelDb + attackCoeff * (smoothedLevelDb - newLevelDb);
            else
                smoothedLevelDb = newLevelDb + releaseCoeff * (smoothedLevelDb - newLevelDb);
            
            repaint();
        }
        
    private:
        float smoothedLevelDb = -100.0f;
        float attackCoeff = 0.0f;
        float releaseCoeff = 0.0f;
    };
    
    // Gain reduction meter (horizontal) with ballistics
    class GainReductionMeter : public juce::Component
    {
    public:
        GainReductionMeter()
        {
            // Ballistics: fast attack (50ms), medium release (200ms)
            attackCoeff = std::exp(-1.0f / (0.05f * 30.0f)); // 30 Hz update rate
            releaseCoeff = std::exp(-1.0f / (0.2f * 30.0f));
        }
        
        void paint(juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();
            
            // Background
            g.setColour(juce::Colour(0xff1a1a1a));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            // Border
            g.setColour(juce::Colour(0xff3a3a3a));
            g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
            
            // Meter fill (from left, showing reduction, using smoothed value)
            // Scale: 0-12 dB for better visual sensitivity
            auto reduction = juce::jmap(smoothedReductionDb, 0.0f, 12.0f, 0.0f, 1.0f);
            reduction = juce::jlimit(0.0f, 1.0f, reduction);
            
            if (reduction > 0.0f)
            {
                auto fillWidth = bounds.getWidth() * reduction;
                auto fillBounds = bounds.withWidth(fillWidth).reduced(2.0f);
                
                g.setGradientFill(juce::ColourGradient(
                    juce::Colour(0xff4a9eff), 0.0f, 0.0f,
                    juce::Colour(0xffff4a4a), fillBounds.getRight(), 0.0f, false));
                g.fillRoundedRectangle(fillBounds, 2.0f);
            }
            
            // Text
            g.setColour(juce::Colours::white);
            g.setFont(10.0f);
            auto text = juce::String(smoothedReductionDb, 1) + " dB";
            g.drawText(text, bounds, juce::Justification::centred, true);
        }
        
        void setReduction(float newReductionDb)
        {
            // Apply ballistics: fast attack, slower release
            if (newReductionDb > smoothedReductionDb)
                smoothedReductionDb = newReductionDb + attackCoeff * (smoothedReductionDb - newReductionDb);
            else
                smoothedReductionDb = newReductionDb + releaseCoeff * (smoothedReductionDb - newReductionDb);
            
            repaint();
        }
        
    private:
        float smoothedReductionDb = 0.0f;
        float attackCoeff = 0.0f;
        float releaseCoeff = 0.0f;
    };
    
    // Gain Reduction History Graph
    class GainReductionGraph : public juce::Component
    {
    public:
        void paint(juce::Graphics& g) override
        {
            auto bounds = getLocalBounds().toFloat();
            
            // Background
            g.setColour(juce::Colour(0xff1a1a1a));
            g.fillRoundedRectangle(bounds, 4.0f);
            
            // Border
            g.setColour(juce::Colour(0xff3a3a3a));
            g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
            
            // Grid lines
            g.setColour(juce::Colour(0xff2a2a2a));
            for (int i = 1; i < 4; ++i)
            {
                float y = bounds.getHeight() * i / 4.0f;
                g.drawLine(2.0f, y, bounds.getWidth() - 2.0f, y, 1.0f);
            }
            
            // Draw graph
            if (historyData.size() < 2)
                return;
            
            juce::Path path;
            auto width = bounds.getWidth() - 4.0f;
            auto height = bounds.getHeight() - 4.0f;
            
            for (size_t i = 0; i < historyData.size(); ++i)
            {
                float x = 2.0f + (i * width / (historyData.size() - 1));
                // Scale: 0-12 dB to match the meter
                float normalized = juce::jmap(historyData[i], 0.0f, 12.0f, 0.0f, 1.0f);
                float y = bounds.getHeight() - 2.0f - (normalized * height);
                
                if (i == 0)
                    path.startNewSubPath(x, y);
                else
                    path.lineTo(x, y);
            }
            
            // Gradient fill under curve
            juce::Path fillPath = path;
            fillPath.lineTo(bounds.getWidth() - 2.0f, bounds.getHeight() - 2.0f);
            fillPath.lineTo(2.0f, bounds.getHeight() - 2.0f);
            fillPath.closeSubPath();
            
            g.setGradientFill(juce::ColourGradient(
                juce::Colour(0xff4a9eff).withAlpha(0.3f), 0.0f, 0.0f,
                juce::Colour(0xff4a9eff).withAlpha(0.0f), 0.0f, bounds.getHeight(), false));
            g.fillPath(fillPath);
            
            // Draw line
            g.setColour(juce::Colour(0xff4a9eff));
            g.strokePath(path, juce::PathStrokeType(2.0f));
        }
        
        void updateHistory(const float* data, int numSamples)
        {
            historyData.clear();
            for (int i = 0; i < numSamples; ++i)
                historyData.push_back(data[i]);
            repaint();
        }
        
    private:
        std::vector<float> historyData;
    };

    // Custom rotary slider style
    class CustomRotarySlider : public juce::Slider
    {
    public:
        CustomRotarySlider() : juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, 
                                             juce::Slider::TextBoxBelow) {}
    };

    // Sliders
    CustomRotarySlider thresholdSlider;
    CustomRotarySlider ratioSlider;
    CustomRotarySlider kneeSlider;
    CustomRotarySlider attackSlider;
    CustomRotarySlider releaseSlider;
    CustomRotarySlider makeupSlider;
    CustomRotarySlider inputSlider;
    CustomRotarySlider mixSlider;
    CustomRotarySlider scHpfSlider;
    CustomRotarySlider lookAheadSlider;

    // Labels
    juce::Label thresholdLabel;
    juce::Label ratioLabel;
    juce::Label kneeLabel;
    juce::Label attackLabel;
    juce::Label releaseLabel;
    juce::Label makeupLabel;
    juce::Label inputLabel;
    juce::Label mixLabel;
    juce::Label grLabel;  // Gain reduction label
    juce::Label scHpfLabel;
    juce::Label lookAheadLabel;
    juce::Label detectionModeLabel;
    juce::Label advancedLabel;
    juce::Label adaptiveReleaseLabel;
    juce::Label adaptiveReleaseValue;
    juce::Label detectionModeStatus;
    juce::Label detectionLevelLabel;
    juce::Label detectionLevelValue;
    juce::Label versionLabel;
    
    // Meters
    LevelMeter inputMeter;
    LevelMeter outputMeter;
    GainReductionMeter gainReductionMeter;
    GainReductionGraph gainReductionGraph;
    juce::Label inputMeterLabel;
    juce::Label outputMeterLabel;
    juce::Label inputMeterValue;
    juce::Label outputMeterValue;
    juce::Label graphLabel;
    
    // Preset Management
    juce::ComboBox presetComboBox;
    juce::TextButton savePresetButton;
    juce::TextButton deletePresetButton;
    juce::Label presetLabel;
    
    // Auto Makeup Gain
    juce::TextButton autoMakeupButton;
    
    // Advanced features
    juce::ComboBox detectionModeCombo;
    juce::TextButton autoReleaseButton;
    
    void updatePresetList();
    void showSavePresetDialog();
    void deleteCurrentPreset();

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> thresholdAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ratioAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> kneeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> makeupAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> scHpfAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lookAheadAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> detectionModeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoReleaseAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoMakeupAttachment;
    
    // Peak hold for detection level display
    float peakDetectionLevel = -100.0f;
    int peakHoldCounter = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FJNCompressorAudioProcessorEditor)
};
