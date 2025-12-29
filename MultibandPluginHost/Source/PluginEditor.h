#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "BandComponent.h"

class FrequencyDisplay : public juce::Component
{
public:
    static constexpr int numBands = 4;

    FrequencyDisplay();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    void setCrossoverFrequency(int index, float freq);
    float getCrossoverFrequency(int index) const;

    void setBandGain(int bandIndex, float gainDb);
    float getBandGain(int bandIndex) const;

    std::function<void(int, float)> onCrossoverChanged;
    std::function<void(int, float)> onBandGainChanged;

private:
    std::array<float, numBands - 1> crossoverFreqs{250.0f, 1000.0f, 4000.0f};
    std::array<float, numBands> bandGains{0.0f, 0.0f, 0.0f, 0.0f};
    std::array<juce::Colour, numBands> bandColours{
        juce::Colour(0xFF4A90D9),
        juce::Colour(0xFF50C878),
        juce::Colour(0xFFFFB347),
        juce::Colour(0xFFFF6B6B)
    };

    int draggedCrossover = -1;
    int draggedBand = -1;
    int dragStartY = 0;
    float dragStartGain = 0.0f;

    float freqToX(float freq) const;
    float xToFreq(float x) const;
    float gainToY(float gain) const;
    float yToGain(float y) const;

    static constexpr float minFreq = 20.0f;
    static constexpr float maxFreq = 20000.0f;
    static constexpr float minGainDb = -24.0f;
    static constexpr float maxGainDb = 24.0f;
};

class MultibandPluginHostEditor : public juce::AudioProcessorEditor,
                                   public juce::Timer
{
public:
    explicit MultibandPluginHostEditor(MultibandPluginHostProcessor&);
    ~MultibandPluginHostEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    MultibandPluginHostProcessor& processorRef;

    FrequencyDisplay frequencyDisplay;
    std::array<std::unique_ptr<BandComponent>, 4> bandComponents;
    juce::TextButton overlapButton{"Overlap: OFF"};
    juce::TextButton scanButton{"Scan Plugins"};

    std::unique_ptr<juce::FileChooser> fileChooser;

    void updateBandComponents();
    void showPluginSelector(int bandIndex);
    void handlePluginSelection(int bandIndex, const juce::PluginDescription& desc);

    juce::Colour getBandColour(int index) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MultibandPluginHostEditor)
};
