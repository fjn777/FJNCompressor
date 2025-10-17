#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
FJNCompressorAudioProcessorEditor::FJNCompressorAudioProcessorEditor (FJNCompressorAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Window size - larger for advanced features
    setSize (800, 650);

    // Configure sliders and labels
    auto configureSlider = [this](CustomRotarySlider& slider, juce::Label& label, 
                                  const juce::String& labelText, const juce::String& paramID)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 20);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff4a9eff));
        slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(slider);

        label.setText(labelText, juce::dontSendNotification);
        label.setFont(juce::Font(14.0f, juce::Font::bold));
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        label.attachToComponent(&slider, false);
        addAndMakeVisible(label);
    };

    configureSlider(inputSlider, inputLabel, "INPUT", "input");
    configureSlider(thresholdSlider, thresholdLabel, "THRESHOLD", "threshold");
    configureSlider(ratioSlider, ratioLabel, "RATIO", "ratio");
    configureSlider(kneeSlider, kneeLabel, "KNEE", "knee");
    configureSlider(attackSlider, attackLabel, "ATTACK", "attack");
    configureSlider(releaseSlider, releaseLabel, "RELEASE", "release");
    configureSlider(makeupSlider, makeupLabel, "MAKEUP", "makeup");
    configureSlider(mixSlider, mixLabel, "MIX", "mix");
    configureSlider(scHpfSlider, scHpfLabel, "HPF", "scHpf");
    configureSlider(lookAheadSlider, lookAheadLabel, "LOOKAHEAD", "lookAhead");

    // Configure meters
    addAndMakeVisible(inputMeter);
    addAndMakeVisible(outputMeter);
    addAndMakeVisible(gainReductionMeter);
    
    inputMeterLabel.setText("IN", juce::dontSendNotification);
    inputMeterLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    inputMeterLabel.setJustificationType(juce::Justification::centred);
    inputMeterLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(inputMeterLabel);
    
    outputMeterLabel.setText("OUT", juce::dontSendNotification);
    outputMeterLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    outputMeterLabel.setJustificationType(juce::Justification::centred);
    outputMeterLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(outputMeterLabel);
    
    inputMeterValue.setText("-inf", juce::dontSendNotification);
    inputMeterValue.setFont(juce::Font(9.0f));
    inputMeterValue.setJustificationType(juce::Justification::centred);
    inputMeterValue.setColour(juce::Label::textColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(inputMeterValue);
    
    outputMeterValue.setText("-inf", juce::dontSendNotification);
    outputMeterValue.setFont(juce::Font(9.0f));
    outputMeterValue.setJustificationType(juce::Justification::centred);
    outputMeterValue.setColour(juce::Label::textColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(outputMeterValue);
    
    grLabel.setText("GAIN REDUCTION", juce::dontSendNotification);
    grLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    grLabel.setJustificationType(juce::Justification::centred);
    grLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(grLabel);

    // Create attachments
    inputAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "input", inputSlider);
    thresholdAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "threshold", thresholdSlider);
    ratioAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "ratio", ratioSlider);
    kneeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "knee", kneeSlider);
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "attack", attackSlider);
    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "release", releaseSlider);
    makeupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "makeup", makeupSlider);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "mix", mixSlider);
    scHpfAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "scHpf", scHpfSlider);
    lookAheadAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.apvts, "lookAhead", lookAheadSlider);
    
    // Custom text formatting for sliders (must be AFTER attachments)
    
    // Input Gain: dB
    inputSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " dB";
    };
    inputSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.-+").getDoubleValue();
    };
    inputSlider.updateText();
    
    // Threshold: dB
    thresholdSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " dB";
    };
    thresholdSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.-+").getDoubleValue();
    };
    thresholdSlider.updateText();
    
    // Ratio: X:1
    ratioSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + ":1";
    };
    ratioSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    ratioSlider.updateText();
    
    // Knee: dB
    kneeSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " dB";
    };
    kneeSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    kneeSlider.updateText();
    
    // Attack: ms
    attackSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " ms";
    };
    attackSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    attackSlider.updateText();
    
    // Release: ms
    releaseSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 0) + " ms";
    };
    releaseSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    releaseSlider.updateText();
    
    // Makeup Gain: dB
    makeupSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " dB";
    };
    makeupSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.-+").getDoubleValue();
    };
    makeupSlider.updateText();
    
    // Mix: %
    mixSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 0) + " %";
    };
    mixSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    mixSlider.updateText();
    
    // Sidechain HPF: Hz
    scHpfSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 0) + " Hz";
    };
    scHpfSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    scHpfSlider.updateText();
    
    // Look-Ahead: ms
    lookAheadSlider.textFromValueFunction = [](double value) {
        return juce::String(value, 1) + " ms";
    };
    lookAheadSlider.valueFromTextFunction = [](const juce::String& text) {
        return text.retainCharacters("0123456789.").getDoubleValue();
    };
    lookAheadSlider.updateText();
    
    // Configure advanced controls
    advancedLabel.setText("ADVANCED", juce::dontSendNotification);
    advancedLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    advancedLabel.setJustificationType(juce::Justification::centred);
    advancedLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(advancedLabel);
    
    detectionModeLabel.setText("Detection", juce::dontSendNotification);
    detectionModeLabel.setFont(juce::Font(10.0f));
    detectionModeLabel.setJustificationType(juce::Justification::centredLeft);
    detectionModeLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(detectionModeLabel);
    
    detectionModeCombo.addItem("Peak", 1);
    detectionModeCombo.addItem("RMS", 2);
    detectionModeCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    detectionModeCombo.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    detectionModeCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(detectionModeCombo);
    
    detectionModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        audioProcessor.apvts, "detectionMode", detectionModeCombo);
    
    detectionModeStatus.setText("Active: Peak", juce::dontSendNotification);
    detectionModeStatus.setFont(juce::Font(9.0f, juce::Font::bold));
    detectionModeStatus.setJustificationType(juce::Justification::centred);
    detectionModeStatus.setColour(juce::Label::textColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(detectionModeStatus);
    
    // Detection level display for debugging
    detectionLevelLabel.setText("Level:", juce::dontSendNotification);
    detectionLevelLabel.setFont(juce::Font(9.0f));
    detectionLevelLabel.setJustificationType(juce::Justification::centredLeft);
    detectionLevelLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(detectionLevelLabel);
    
    detectionLevelValue.setText("-- dB", juce::dontSendNotification);
    detectionLevelValue.setFont(juce::Font(9.0f, juce::Font::bold));
    detectionLevelValue.setJustificationType(juce::Justification::centredRight);
    detectionLevelValue.setColour(juce::Label::textColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(detectionLevelValue);
    
    // Version label (top-right corner)
    versionLabel.setText("v1.01", juce::dontSendNotification);
    versionLabel.setFont(juce::Font(10.0f, juce::Font::bold));
    versionLabel.setJustificationType(juce::Justification::centredRight);
    versionLabel.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
    addAndMakeVisible(versionLabel);
    
    autoReleaseButton.setButtonText("AUTO RELEASE");
    autoReleaseButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a3a3a));
    autoReleaseButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff2a8a2a));
    autoReleaseButton.setClickingTogglesState(true);
    addAndMakeVisible(autoReleaseButton);
    
    autoReleaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "autoRelease", autoReleaseButton);
    
    // Adaptive release display
    adaptiveReleaseLabel.setText("Adaptive:", juce::dontSendNotification);
    adaptiveReleaseLabel.setFont(juce::Font(9.0f));
    adaptiveReleaseLabel.setJustificationType(juce::Justification::centredLeft);
    adaptiveReleaseLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(adaptiveReleaseLabel);
    
    adaptiveReleaseValue.setText("--", juce::dontSendNotification);
    adaptiveReleaseValue.setFont(juce::Font(10.0f, juce::Font::bold));
    adaptiveReleaseValue.setJustificationType(juce::Justification::centredRight);
    adaptiveReleaseValue.setColour(juce::Label::textColourId, juce::Colour(0xff4a9eff));
    addAndMakeVisible(adaptiveReleaseValue);
    
    // Configure gain reduction graph
    addAndMakeVisible(gainReductionGraph);
    graphLabel.setText("GAIN REDUCTION HISTORY", juce::dontSendNotification);
    graphLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    graphLabel.setJustificationType(juce::Justification::centred);
    graphLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(graphLabel);
    
    // Configure preset management
    presetLabel.setText("PRESETS", juce::dontSendNotification);
    presetLabel.setFont(juce::Font(11.0f, juce::Font::bold));
    presetLabel.setJustificationType(juce::Justification::centredLeft);
    presetLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    addAndMakeVisible(presetLabel);
    
    presetComboBox.setTextWhenNothingSelected("Select Preset...");
    presetComboBox.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    presetComboBox.setColour(juce::ComboBox::textColourId, juce::Colours::white);
    presetComboBox.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff4a9eff));
    
    // Use onChange for initial selection
    presetComboBox.onChange = [this]() {
        int selectedId = presetComboBox.getSelectedId();
        if (selectedId > 0)
        {
            auto presetName = presetComboBox.getItemText(selectedId - 1);
            if (presetName.isNotEmpty())
            {
                audioProcessor.loadPreset(presetName);
                // Reset selection so preset can be loaded again
                juce::Timer::callAfterDelay(50, [this]() {
                    presetComboBox.setSelectedId(0, juce::dontSendNotification);
                });
            }
        }
    };
    
    addAndMakeVisible(presetComboBox);
    
    savePresetButton.setButtonText("Save");
    savePresetButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff4a9eff));
    savePresetButton.onClick = [this]() { showSavePresetDialog(); };
    addAndMakeVisible(savePresetButton);
    
    deletePresetButton.setButtonText("Delete");
    deletePresetButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff8a2a2a));
    deletePresetButton.onClick = [this]() { deleteCurrentPreset(); };
    addAndMakeVisible(deletePresetButton);
    
    // Configure auto makeup gain button (toggle)
    autoMakeupButton.setButtonText("AUTO MAKEUP");
    autoMakeupButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff3a3a3a));
    autoMakeupButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff2a8a2a));
    autoMakeupButton.setColour(juce::TextButton::textColourOnId, juce::Colours::white);
    autoMakeupButton.setColour(juce::TextButton::textColourOffId, juce::Colours::lightgrey);
    autoMakeupButton.setClickingTogglesState(true);
    addAndMakeVisible(autoMakeupButton);
    
    autoMakeupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.apvts, "autoMakeup", autoMakeupButton);
    
    // Update preset list
    updatePresetList();
    
    // Start timer for meter updates (30 Hz)
    startTimerHz(30);
}

FJNCompressorAudioProcessorEditor::~FJNCompressorAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void FJNCompressorAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Background gradient
    g.fillAll(juce::Colour(0xff1e1e1e));
    
    auto bounds = getLocalBounds();
    
    // Header background
    auto headerArea = bounds.removeFromTop(60);
    g.setGradientFill(juce::ColourGradient(
        juce::Colour(0xff2a2a2a), 0.0f, 0.0f,
        juce::Colour(0xff1e1e1e), 0.0f, 60.0f, false));
    g.fillRect(headerArea);
    
    // Company name and plugin name on left side
    g.setColour(juce::Colour(0xff4a9eff)); // Blue accent color
    g.setFont(juce::Font(24.0f, juce::Font::bold));
    g.drawText("FJN Audio", 20, 10, 200, 30, juce::Justification::centredLeft, true);
    
    g.setFont(juce::Font(14.0f));
    g.drawText("Compressor", 20, 35, 200, 20, juce::Justification::centredLeft, true);

    // Draw separator line
    g.setColour(juce::Colour(0xff4a9eff).withAlpha(0.3f));
    g.drawLine(20.0f, 60.0f, getWidth() - 20.0f, 60.0f, 2.0f);

    // Draw panel backgrounds for parameter groups
    g.setColour(juce::Colour(0xff252525));
    
    // Input section
    g.fillRoundedRectangle(20.0f, 100.0f, 100.0f, 350.0f, 8.0f);
    
    // Compressor section
    g.fillRoundedRectangle(130.0f, 100.0f, 300.0f, 350.0f, 8.0f);
    
    // Output section
    g.fillRoundedRectangle(440.0f, 100.0f, 100.0f, 350.0f, 8.0f);
    
    // Meters section
    g.fillRoundedRectangle(550.0f, 100.0f, 130.0f, 350.0f, 8.0f);

    // Section titles
    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText("INPUT", 20, 80, 100, 20, juce::Justification::centred);
    g.drawText("COMPRESSION", 130, 80, 300, 20, juce::Justification::centred);
    g.drawText("OUTPUT", 440, 80, 100, 20, juce::Justification::centred);
    g.drawText("METERS", 550, 80, 130, 20, juce::Justification::centred);
}

void FJNCompressorAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    // Header area at top
    auto titleArea = bounds.removeFromTop(60);
    
    // Version label at top-right corner
    versionLabel.setBounds(getWidth() - 60, 5, 55, 20);
    
    // Preset management at top right
    auto presetArea = titleArea.removeFromRight(350).reduced(10, 15);
    presetLabel.setBounds(presetArea.removeFromLeft(60));
    presetArea.removeFromLeft(5);
    presetComboBox.setBounds(presetArea.removeFromLeft(150));
    presetArea.removeFromLeft(5);
    savePresetButton.setBounds(presetArea.removeFromLeft(50));
    presetArea.removeFromLeft(5);
    deletePresetButton.setBounds(presetArea.removeFromLeft(60));
    
    bounds.removeFromTop(40); // Space for section titles
    
    auto sliderBounds = bounds.reduced(20, 10);
    int sliderWidth = 90;
    int sliderHeight = 120;
    int yPos = sliderBounds.getY() + 20;
    int spacing = 10;

    // Input section (left)
    inputSlider.setBounds(30, yPos, sliderWidth, sliderHeight);
    
    // Compressor parameters (center)
    int centerX = 140;
    thresholdSlider.setBounds(centerX, yPos, sliderWidth, sliderHeight);
    ratioSlider.setBounds(centerX + sliderWidth + spacing, yPos, sliderWidth, sliderHeight);
    kneeSlider.setBounds(centerX + 2 * (sliderWidth + spacing), yPos, sliderWidth, sliderHeight);
    
    int yPos2 = yPos + sliderHeight + 30;
    attackSlider.setBounds(centerX, yPos2, sliderWidth, sliderHeight);
    releaseSlider.setBounds(centerX + sliderWidth + spacing, yPos2, sliderWidth, sliderHeight);
    
    // Output section (right of compressor)
    makeupSlider.setBounds(470, yPos, sliderWidth, sliderHeight);
    autoMakeupButton.setBounds(470, yPos + sliderHeight + 5, sliderWidth, 20);
    mixSlider.setBounds(470, yPos2 + 25, sliderWidth, sliderHeight);
    
    // Meters section (far right)
    int meterX = 580;
    int meterY = 110;
    int meterWidth = 25;
    int meterHeight = 160;
    
    inputMeterLabel.setBounds(meterX, meterY, meterWidth, 15);
    inputMeter.setBounds(meterX, meterY + 18, meterWidth, meterHeight);
    inputMeterValue.setBounds(meterX - 5, meterY + 18 + meterHeight + 2, meterWidth + 10, 12);
    
    outputMeterLabel.setBounds(meterX + 35, meterY, meterWidth, 15);
    outputMeter.setBounds(meterX + 35, meterY + 18, meterWidth, meterHeight);
    outputMeterValue.setBounds(meterX + 30, meterY + 18 + meterHeight + 2, meterWidth + 10, 12);
    
    // Gain reduction meter (horizontal below level meters)
    grLabel.setBounds(meterX, meterY + meterHeight + 30, 110, 15);
    gainReductionMeter.setBounds(meterX, meterY + meterHeight + 48, 110, 30);
    
    // Gain reduction history graph (below everything)
    graphLabel.setBounds(140, 430, 300, 15);
    gainReductionGraph.setBounds(140, 450, 300, 50);
    
    // Advanced features section (bottom)
    int advY = 515;
    advancedLabel.setBounds(20, advY - 5, 100, 15);
    
    scHpfSlider.setBounds(140, advY + 15, 80, 120);
    lookAheadSlider.setBounds(250, advY + 15, 80, 120);
    
    detectionModeLabel.setBounds(350, advY + 35, 70, 20);
    detectionModeCombo.setBounds(350, advY + 60, 70, 25);
    detectionModeStatus.setBounds(350, advY + 88, 70, 15);
    detectionLevelLabel.setBounds(350, advY + 105, 35, 15);
    detectionLevelValue.setBounds(385, advY + 105, 35, 15);
    
    autoReleaseButton.setBounds(430, advY + 60, 100, 25);
    
    // Adaptive release display (below auto release button)
    adaptiveReleaseLabel.setBounds(430, advY + 90, 50, 15);
    adaptiveReleaseValue.setBounds(480, advY + 90, 50, 15);
}

void FJNCompressorAudioProcessorEditor::timerCallback()
{
    // Update meters from audio processor
    float inputLevel = audioProcessor.getInputLevel();
    float outputLevel = audioProcessor.getOutputLevel();
    
    inputMeter.setLevel(inputLevel);
    outputMeter.setLevel(outputLevel);
    gainReductionMeter.setReduction(audioProcessor.getGainReduction());
    
    // Update meter value labels
    if (inputLevel < -60.0f)
        inputMeterValue.setText("-inf", juce::dontSendNotification);
    else
        inputMeterValue.setText(juce::String(inputLevel, 1), juce::dontSendNotification);
    
    if (outputLevel < -60.0f)
        outputMeterValue.setText("-inf", juce::dontSendNotification);
    else
        outputMeterValue.setText(juce::String(outputLevel, 1), juce::dontSendNotification);
    
    // Update gain reduction history graph
    float history[256];
    audioProcessor.getGainReductionHistory(history, 256);
    gainReductionGraph.updateHistory(history, 256);
    
    // Update adaptive release display
    auto autoReleaseEnabled = audioProcessor.apvts.getRawParameterValue("autoRelease")->load() > 0.5f;
    if (autoReleaseEnabled)
    {
        float adaptiveRelease = audioProcessor.getAdaptiveReleaseTime();
        adaptiveReleaseValue.setText(juce::String(adaptiveRelease, 0) + " ms", juce::dontSendNotification);
    }
    else
    {
        adaptiveReleaseValue.setText("--", juce::dontSendNotification);
    }
    
    // Update detection mode status
    auto detectionMode = audioProcessor.apvts.getRawParameterValue("detectionMode")->load();
    if (detectionMode > 0.5f)
        detectionModeStatus.setText("Active: RMS", juce::dontSendNotification);
    else
        detectionModeStatus.setText("Active: Peak", juce::dontSendNotification);
    
    // Update detection level display with peak hold
    float detectionLevel = audioProcessor.getDetectionLevel();
    
    // Peak hold logic: hold peak for ~1 second (30 frames at 30Hz)
    if (detectionLevel > peakDetectionLevel)
    {
        peakDetectionLevel = detectionLevel;
        peakHoldCounter = 30;  // Hold for 1 second
    }
    else if (peakHoldCounter > 0)
    {
        --peakHoldCounter;
    }
    else
    {
        // Slowly decay if no new peak
        peakDetectionLevel = peakDetectionLevel * 0.95f + detectionLevel * 0.05f;
    }
    
    detectionLevelValue.setText(juce::String(peakDetectionLevel, 1) + " dB", juce::dontSendNotification);
}

//==============================================================================
// Preset Management Functions
//==============================================================================
void FJNCompressorAudioProcessorEditor::updatePresetList()
{
    presetComboBox.clear();
    auto presets = audioProcessor.getAvailablePresets();
    
    for (int i = 0; i < presets.size(); ++i)
        presetComboBox.addItem(presets[i], i + 1);
}

void FJNCompressorAudioProcessorEditor::showSavePresetDialog()
{
    auto* window = new juce::AlertWindow("Save Preset", "Enter preset name:", juce::AlertWindow::NoIcon);
    window->addTextEditor("presetName", "", "Preset Name:");
    window->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    
    window->enterModalState(true, juce::ModalCallbackFunction::create([this, window](int result)
    {
        if (result == 1)
        {
            auto presetName = window->getTextEditorContents("presetName");
            if (presetName.isNotEmpty())
            {
                audioProcessor.savePreset(presetName);
                updatePresetList();
                
                // Select the newly saved preset
                for (int i = 0; i < presetComboBox.getNumItems(); ++i)
                {
                    if (presetComboBox.getItemText(i) == presetName)
                    {
                        presetComboBox.setSelectedItemIndex(i);
                        break;
                    }
                }
            }
        }
        delete window;
    }), true);
}

void FJNCompressorAudioProcessorEditor::deleteCurrentPreset()
{
    auto presetName = presetComboBox.getText();
    if (presetName.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "No Preset Selected",
            "Please select a preset to delete.");
        return;
    }
    
    juce::AlertWindow::showOkCancelBox(
        juce::AlertWindow::QuestionIcon,
        "Delete Preset",
        "Are you sure you want to delete '" + presetName + "'?",
        "Delete",
        "Cancel",
        nullptr,
        juce::ModalCallbackFunction::create([this, presetName](int result)
        {
            if (result == 1) // OK button
            {
                auto presetsFolder = audioProcessor.getPresetsFolder();
                auto presetFile = presetsFolder.getChildFile(presetName + ".fxp");
                
                if (presetFile.existsAsFile())
                {
                    presetFile.deleteFile();
                    updatePresetList();
                    presetComboBox.setSelectedItemIndex(-1);
                    
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::AlertWindow::InfoIcon,
                        "Preset Deleted",
                        "Preset '" + presetName + "' deleted successfully!");
                }
            }
        }));
}
