#include "PluginEditor.h"

FrequencyDisplay::FrequencyDisplay()
{
}

void FrequencyDisplay::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    g.setColour(juce::Colour(0xFF1E1E1E));
    g.fillRoundedRectangle(bounds, 8.0f);

    g.setColour(juce::Colour(0xFF333333));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.3f));
    g.setFont(10.0f);

    std::array<float, 8> freqMarkers = {50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f};
    for (float freq : freqMarkers)
    {
        float x = freqToX(freq);
        g.drawVerticalLine(static_cast<int>(x), bounds.getY() + 20, bounds.getBottom() - 10);

        juce::String label;
        if (freq >= 1000.0f)
            label = juce::String(static_cast<int>(freq / 1000)) + "k";
        else
            label = juce::String(static_cast<int>(freq));

        g.drawText(label, static_cast<int>(x) - 20, static_cast<int>(bounds.getY()), 40, 18,
                   juce::Justification::centred);
    }

    float zeroY = gainToY(0.0f);
    g.setColour(juce::Colours::white.withAlpha(0.2f));
    g.drawHorizontalLine(static_cast<int>(zeroY), bounds.getX() + 10, bounds.getRight() - 10);

    float prevX = bounds.getX();
    for (int i = 0; i < numBands; ++i)
    {
        float nextX;
        if (i < numBands - 1)
            nextX = freqToX(crossoverFreqs[i]);
        else
            nextX = bounds.getRight();

        float bandY = gainToY(bandGains[i]);
        float bandHeight = zeroY - bandY;

        g.setColour(bandColours[i].withAlpha(0.4f));
        if (bandHeight > 0)
            g.fillRect(prevX, bandY, nextX - prevX, bandHeight);
        else
            g.fillRect(prevX, zeroY, nextX - prevX, -bandHeight);

        g.setColour(bandColours[i]);
        g.drawLine(prevX, bandY, nextX, bandY, 2.0f);

        prevX = nextX;
    }

    for (int i = 0; i < numBands - 1; ++i)
    {
        float x = freqToX(crossoverFreqs[i]);

        g.setColour(juce::Colours::white);
        g.drawVerticalLine(static_cast<int>(x), bounds.getY() + 20, bounds.getBottom() - 10);

        g.setColour(juce::Colours::white);
        g.fillEllipse(x - 6, bounds.getCentreY() - 6, 12, 12);

        juce::String freqLabel;
        if (crossoverFreqs[i] >= 1000.0f)
            freqLabel = juce::String(crossoverFreqs[i] / 1000.0f, 1) + "k";
        else
            freqLabel = juce::String(static_cast<int>(crossoverFreqs[i]));

        g.setFont(11.0f);
        g.drawText(freqLabel, static_cast<int>(x) - 25, static_cast<int>(bounds.getBottom()) - 25, 50, 20,
                   juce::Justification::centred);
    }
}

void FrequencyDisplay::resized()
{
}

void FrequencyDisplay::mouseDown(const juce::MouseEvent& event)
{
    auto bounds = getLocalBounds().toFloat();
    auto pos = event.getPosition();

    for (int i = 0; i < numBands - 1; ++i)
    {
        float x = freqToX(crossoverFreqs[i]);
        if (std::abs(pos.getX() - x) < 15)
        {
            draggedCrossover = i;
            return;
        }
    }

    float clickX = static_cast<float>(pos.getX());
    float prevX = bounds.getX();

    for (int i = 0; i < numBands; ++i)
    {
        float nextX;
        if (i < numBands - 1)
            nextX = freqToX(crossoverFreqs[i]);
        else
            nextX = bounds.getRight();

        if (clickX >= prevX && clickX < nextX)
        {
            draggedBand = i;
            dragStartY = pos.getY();
            dragStartGain = bandGains[i];
            return;
        }

        prevX = nextX;
    }
}

void FrequencyDisplay::mouseDrag(const juce::MouseEvent& event)
{
    if (draggedCrossover >= 0)
    {
        float newFreq = xToFreq(static_cast<float>(event.getPosition().getX()));

        float minFreqLimit = (draggedCrossover == 0) ? minFreq : crossoverFreqs[draggedCrossover - 1] * 1.1f;
        float maxFreqLimit = (draggedCrossover == numBands - 2) ? maxFreq : crossoverFreqs[draggedCrossover + 1] * 0.9f;

        newFreq = juce::jlimit(minFreqLimit, maxFreqLimit, newFreq);
        crossoverFreqs[draggedCrossover] = newFreq;

        if (onCrossoverChanged)
            onCrossoverChanged(draggedCrossover, newFreq);

        repaint();
    }
    else if (draggedBand >= 0)
    {
        int deltaY = dragStartY - event.getPosition().getY();
        float gainChange = deltaY * 0.2f;
        float newGain = juce::jlimit(minGainDb, maxGainDb, dragStartGain + gainChange);

        bandGains[draggedBand] = newGain;

        if (onBandGainChanged)
            onBandGainChanged(draggedBand, newGain);

        repaint();
    }
}

void FrequencyDisplay::mouseUp(const juce::MouseEvent&)
{
    draggedCrossover = -1;
    draggedBand = -1;
}

void FrequencyDisplay::setCrossoverFrequency(int index, float freq)
{
    if (index >= 0 && index < numBands - 1)
    {
        crossoverFreqs[index] = freq;
        repaint();
    }
}

float FrequencyDisplay::getCrossoverFrequency(int index) const
{
    if (index >= 0 && index < numBands - 1)
        return crossoverFreqs[index];
    return 1000.0f;
}

void FrequencyDisplay::setBandGain(int bandIndex, float gainDb)
{
    if (bandIndex >= 0 && bandIndex < numBands)
    {
        bandGains[bandIndex] = gainDb;
        repaint();
    }
}

float FrequencyDisplay::getBandGain(int bandIndex) const
{
    if (bandIndex >= 0 && bandIndex < numBands)
        return bandGains[bandIndex];
    return 0.0f;
}

float FrequencyDisplay::freqToX(float freq) const
{
    auto bounds = getLocalBounds().toFloat();
    float logMin = std::log10(minFreq);
    float logMax = std::log10(maxFreq);
    float logFreq = std::log10(freq);
    float normalized = (logFreq - logMin) / (logMax - logMin);
    return bounds.getX() + 30 + normalized * (bounds.getWidth() - 60);
}

float FrequencyDisplay::xToFreq(float x) const
{
    auto bounds = getLocalBounds().toFloat();
    float normalized = (x - bounds.getX() - 30) / (bounds.getWidth() - 60);
    normalized = juce::jlimit(0.0f, 1.0f, normalized);
    float logMin = std::log10(minFreq);
    float logMax = std::log10(maxFreq);
    float logFreq = logMin + normalized * (logMax - logMin);
    return std::pow(10.0f, logFreq);
}

float FrequencyDisplay::gainToY(float gain) const
{
    auto bounds = getLocalBounds().toFloat();
    float normalized = (gain - minGainDb) / (maxGainDb - minGainDb);
    return bounds.getBottom() - 30 - normalized * (bounds.getHeight() - 60);
}

float FrequencyDisplay::yToGain(float y) const
{
    auto bounds = getLocalBounds().toFloat();
    float normalized = (bounds.getBottom() - 30 - y) / (bounds.getHeight() - 60);
    normalized = juce::jlimit(0.0f, 1.0f, normalized);
    return minGainDb + normalized * (maxGainDb - minGainDb);
}

MultibandPluginHostEditor::MultibandPluginHostEditor(MultibandPluginHostProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    setSize(900, 700);

    addAndMakeVisible(frequencyDisplay);

    std::array<juce::Colour, 4> colours = {
        juce::Colour(0xFF4A90D9),
        juce::Colour(0xFF50C878),
        juce::Colour(0xFFFFB347),
        juce::Colour(0xFFFF6B6B)
    };

    for (int i = 0; i < 4; ++i)
    {
        bandComponents[i] = std::make_unique<BandComponent>(i, colours[i]);
        addAndMakeVisible(*bandComponents[i]);

        bandComponents[i]->onGainChanged = [this](int bandIndex, float gain) {
            processorRef.setBandGain(bandIndex, gain);
            frequencyDisplay.setBandGain(bandIndex, gain);
        };

        bandComponents[i]->onPluginSlotClicked = [this](int bandIndex) {
            showPluginSelector(bandIndex);
        };

        bandComponents[i]->onRemovePluginClicked = [this](int bandIndex) {
            processorRef.getPluginHostManager().removePluginFromBand(bandIndex);
            bandComponents[bandIndex]->setPluginName("");
        };
    }

    frequencyDisplay.onCrossoverChanged = [this](int index, float freq) {
        processorRef.setCrossoverFrequency(index, freq);
        updateBandComponents();
    };

    frequencyDisplay.onBandGainChanged = [this](int bandIndex, float gain) {
        processorRef.setBandGain(bandIndex, gain);
        bandComponents[bandIndex]->setGainDb(gain);
    };

    addAndMakeVisible(overlapButton);
    overlapButton.setClickingTogglesState(true);
    overlapButton.onClick = [this]() {
        bool enabled = overlapButton.getToggleState();
        processorRef.setOverlapEnabled(enabled);
        overlapButton.setButtonText(enabled ? "Overlap: ON" : "Overlap: OFF");
    };

    addAndMakeVisible(scanButton);
    scanButton.onClick = [this]() {
        processorRef.getPluginHostManager().scanDefaultLocations();
    };

    updateBandComponents();
    startTimerHz(30);
}

MultibandPluginHostEditor::~MultibandPluginHostEditor()
{
    stopTimer();
}

void MultibandPluginHostEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xFF2D2D2D));

    g.setColour(juce::Colours::white);
    g.setFont(24.0f);
    g.drawText("Multiband Plugin Host", getLocalBounds().removeFromTop(50), juce::Justification::centred);
}

void MultibandPluginHostEditor::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop(50);

    auto topSection = bounds.removeFromTop(250);
    topSection.reduce(20, 10);

    auto buttonArea = topSection.removeFromRight(120);
    buttonArea.reduce(5, 0);
    scanButton.setBounds(buttonArea.removeFromTop(40));
    buttonArea.removeFromTop(10);
    overlapButton.setBounds(buttonArea.removeFromTop(40));

    frequencyDisplay.setBounds(topSection);

    bounds.removeFromTop(20);

    auto bandSection = bounds.reduced(20, 10);
    int bandWidth = bandSection.getWidth() / 4;

    for (int i = 0; i < 4; ++i)
    {
        bandComponents[i]->setBounds(bandSection.removeFromLeft(bandWidth).reduced(5, 0));
    }
}

void MultibandPluginHostEditor::timerCallback()
{
    for (int i = 0; i < 3; ++i)
    {
        float freq = processorRef.getCrossoverFrequency(i);
        frequencyDisplay.setCrossoverFrequency(i, freq);
    }
    
    for (int i = 0; i < 4; ++i)
    {
        float gain = processorRef.getBandGain(i);
        frequencyDisplay.setBandGain(i, gain);
        bandComponents[i]->setGainDb(gain);
    }
}

void MultibandPluginHostEditor::updateBandComponents()
{
    float prevFreq = 20.0f;
    for (int i = 0; i < 4; ++i)
    {
        float highFreq;
        if (i < 3)
            highFreq = frequencyDisplay.getCrossoverFrequency(i);
        else
            highFreq = 20000.0f;

        bandComponents[i]->setFrequencyRange(prevFreq, highFreq);
        prevFreq = highFreq;
    }
}

void MultibandPluginHostEditor::showPluginSelector(int bandIndex)
{
    auto& pluginList = processorRef.getPluginHostManager().getKnownPlugins();
    auto types = pluginList.getTypes();

    if (types.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::InfoIcon,
            "No Plugins Found",
            "No plugins have been scanned yet. Click 'Scan Plugins' to search for available plugins.",
            "OK");
        return;
    }

    juce::PopupMenu menu;
    int itemId = 1;

    for (const auto& desc : types)
    {
        menu.addItem(itemId++, desc.name + " (" + desc.pluginFormatName + ")");
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(bandComponents[bandIndex].get()),
                       [this, bandIndex, types](int result) {
                           if (result > 0 && result <= types.size())
                           {
                               handlePluginSelection(bandIndex, types[result - 1]);
                           }
                       });
}

void MultibandPluginHostEditor::handlePluginSelection(int bandIndex, const juce::PluginDescription& desc)
{
    if (processorRef.getPluginHostManager().loadPluginForBand(bandIndex, desc))
    {
        bandComponents[bandIndex]->setPluginName(desc.name);
    }
    else
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Plugin Load Failed",
            "Failed to load plugin: " + desc.name,
            "OK");
    }
}

juce::Colour MultibandPluginHostEditor::getBandColour(int index) const
{
    std::array<juce::Colour, 4> colours = {
        juce::Colour(0xFF4A90D9),
        juce::Colour(0xFF50C878),
        juce::Colour(0xFFFFB347),
        juce::Colour(0xFFFF6B6B)
    };
    return colours[index % 4];
}
