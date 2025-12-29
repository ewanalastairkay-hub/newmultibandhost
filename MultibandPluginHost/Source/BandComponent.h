#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>

class BandComponent : public juce::Component
{
public:
    BandComponent(int bandIndex, const juce::Colour& colour);
    ~BandComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    void setFrequencyRange(float lowFreq, float highFreq);
    float getLowFrequency() const { return lowFrequency; }
    float getHighFrequency() const { return highFrequency; }

    void setGainDb(float gain);
    float getGainDb() const { return gainDb; }

    void setPluginName(const juce::String& name);
    const juce::String& getPluginName() const { return pluginName; }

    std::function<void(int, float, float)> onFrequencyChanged;
    std::function<void(int, float)> onGainChanged;
    std::function<void(int)> onPluginSlotClicked;
    std::function<void(int)> onRemovePluginClicked;

private:
    int bandIndex;
    juce::Colour bandColour;
    float lowFrequency = 20.0f;
    float highFrequency = 20000.0f;
    float gainDb = 0.0f;
    juce::String pluginName;

    juce::Rectangle<int> pluginSlotBounds;
    juce::Rectangle<int> removeButtonBounds;
    juce::Rectangle<int> gainSliderBounds;

    bool isDraggingGain = false;
    float dragStartGain = 0.0f;
    int dragStartY = 0;

    static constexpr float minFreq = 20.0f;
    static constexpr float maxFreq = 20000.0f;
    static constexpr float minGainDb = -24.0f;
    static constexpr float maxGainDb = 24.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandComponent)
};
