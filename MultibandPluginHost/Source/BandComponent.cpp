#include "BandComponent.h"

BandComponent::BandComponent(int index, const juce::Colour& colour)
    : bandIndex(index), bandColour(colour)
{
}

void BandComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().reduced(2);

    g.setColour(bandColour.withAlpha(0.3f));
    g.fillRoundedRectangle(bounds.toFloat(), 8.0f);

    g.setColour(bandColour);
    g.drawRoundedRectangle(bounds.toFloat(), 8.0f, 2.0f);

    g.setColour(juce::Colours::white);
    g.setFont(14.0f);

    juce::String freqText;
    if (lowFrequency < 1000.0f)
        freqText = juce::String(static_cast<int>(lowFrequency)) + "Hz";
    else
        freqText = juce::String(lowFrequency / 1000.0f, 1) + "kHz";

    freqText += " - ";

    if (highFrequency < 1000.0f)
        freqText += juce::String(static_cast<int>(highFrequency)) + "Hz";
    else
        freqText += juce::String(highFrequency / 1000.0f, 1) + "kHz";

    g.drawText(freqText, bounds.removeFromTop(25), juce::Justification::centred);

    g.setFont(12.0f);
    juce::String gainText = juce::String(gainDb, 1) + " dB";
    g.drawText(gainText, bounds.removeFromTop(20), juce::Justification::centred);

    pluginSlotBounds = bounds.reduced(10).removeFromTop(50);
    g.setColour(juce::Colours::darkgrey);
    g.fillRoundedRectangle(pluginSlotBounds.toFloat(), 4.0f);
    g.setColour(juce::Colours::grey);
    g.drawRoundedRectangle(pluginSlotBounds.toFloat(), 4.0f, 1.0f);

    g.setColour(juce::Colours::white);
    if (pluginName.isEmpty())
    {
        g.drawText("Click to load plugin", pluginSlotBounds, juce::Justification::centred);
    }
    else
    {
        g.drawText(pluginName, pluginSlotBounds.reduced(5, 0), juce::Justification::centredLeft);

        removeButtonBounds = pluginSlotBounds.removeFromRight(25).reduced(3);
        g.setColour(juce::Colours::red.withAlpha(0.7f));
        g.fillRoundedRectangle(removeButtonBounds.toFloat(), 3.0f);
        g.setColour(juce::Colours::white);
        g.drawText("X", removeButtonBounds, juce::Justification::centred);
    }

    auto remainingBounds = bounds.reduced(10);
    remainingBounds.removeFromTop(60);
    
    g.setColour(juce::Colours::white.withAlpha(0.5f));
    g.setFont(10.0f);
    g.drawText("Drag vertically to adjust gain", remainingBounds, juce::Justification::centredTop);
}

void BandComponent::resized()
{
}

void BandComponent::mouseDown(const juce::MouseEvent& event)
{
    if (pluginSlotBounds.contains(event.getPosition()))
    {
        if (!pluginName.isEmpty() && removeButtonBounds.contains(event.getPosition()))
        {
            if (onRemovePluginClicked)
                onRemovePluginClicked(bandIndex);
        }
        else
        {
            if (onPluginSlotClicked)
                onPluginSlotClicked(bandIndex);
        }
    }
    else
    {
        isDraggingGain = true;
        dragStartGain = gainDb;
        dragStartY = event.getPosition().getY();
    }
}

void BandComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (isDraggingGain)
    {
        int deltaY = dragStartY - event.getPosition().getY();
        float gainChange = deltaY * 0.2f;
        float newGain = juce::jlimit(minGainDb, maxGainDb, dragStartGain + gainChange);

        if (std::abs(newGain - gainDb) > 0.01f)
        {
            gainDb = newGain;
            repaint();

            if (onGainChanged)
                onGainChanged(bandIndex, gainDb);
        }
    }
}

void BandComponent::mouseUp(const juce::MouseEvent&)
{
    isDraggingGain = false;
}

void BandComponent::setFrequencyRange(float lowFreq, float highFreq)
{
    lowFrequency = juce::jlimit(minFreq, maxFreq, lowFreq);
    highFrequency = juce::jlimit(minFreq, maxFreq, highFreq);
    repaint();
}

void BandComponent::setGainDb(float gain)
{
    gainDb = juce::jlimit(minGainDb, maxGainDb, gain);
    repaint();
}

void BandComponent::setPluginName(const juce::String& name)
{
    pluginName = name;
    repaint();
}
