#include "PluginProcessor.h"
#include "PluginEditor.h"

MultibandPluginHostProcessor::MultibandPluginHostProcessor()
    : AudioProcessor(BusesProperties()
                     .withInput("Input", juce::AudioChannelSet::stereo(), true)
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      crossover(),
      pluginHostManager()
{
    for (int i = 0; i < numBands - 1; ++i)
    {
        apvts.addParameterListener("crossover" + juce::String(i) + "_freq", this);
    }
    for (int i = 0; i < numBands; ++i)
    {
        apvts.addParameterListener("band" + juce::String(i) + "_gain", this);
    }
    apvts.addParameterListener("overlap", this);
}

MultibandPluginHostProcessor::~MultibandPluginHostProcessor()
{
    for (int i = 0; i < numBands - 1; ++i)
    {
        apvts.removeParameterListener("crossover" + juce::String(i) + "_freq", this);
    }
    for (int i = 0; i < numBands; ++i)
    {
        apvts.removeParameterListener("band" + juce::String(i) + "_gain", this);
    }
    apvts.removeParameterListener("overlap", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout MultibandPluginHostProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    float defaultCrossovers[3] = {250.0f, 1000.0f, 4000.0f};

    for (int i = 0; i < numBands - 1; ++i)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"crossover" + juce::String(i) + "_freq", 1},
            "Crossover " + juce::String(i + 1) + " Frequency",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.3f),
            defaultCrossovers[i]));
    }

    for (int i = 0; i < numBands; ++i)
    {
        params.push_back(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{"band" + juce::String(i) + "_gain", 1},
            "Band " + juce::String(i + 1) + " Gain",
            juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f),
            0.0f));
    }

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"overlap", 1},
        "Overlap Mode",
        false));

    return {params.begin(), params.end()};
}

void MultibandPluginHostProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    crossover.prepare(sampleRate, samplesPerBlock, getTotalNumInputChannels());

    for (int i = 0; i < numBands; ++i)
    {
        bandBuffers[i].setSize(getTotalNumInputChannels(), samplesPerBlock);
    }
    
    for (int i = 0; i < numBands - 1; ++i)
    {
        float freq = *apvts.getRawParameterValue("crossover" + juce::String(i) + "_freq");
        crossover.setCrossoverFrequency(i, freq);
    }

    pluginHostManager.prepareAll(sampleRate, samplesPerBlock, getTotalNumInputChannels());
}

void MultibandPluginHostProcessor::releaseResources()
{
    pluginHostManager.releaseAll();
}

bool MultibandPluginHostProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void MultibandPluginHostProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    for (int i = 0; i < numBands; ++i)
    {
        bandBuffers[i].makeCopyOf(buffer, true);
    }

    crossover.process(buffer, bandBuffers, overlapEnabled.load());

    for (int i = 0; i < numBands; ++i)
    {
        float gainDb = *apvts.getRawParameterValue("band" + juce::String(i) + "_gain");
        float gainLinear = juce::Decibels::decibelsToGain(gainDb);
        bandBuffers[i].applyGain(gainLinear);

        pluginHostManager.processPluginForBand(i, bandBuffers[i], midiMessages);
    }

    buffer.clear();
    for (int i = 0; i < numBands; ++i)
    {
        for (int channel = 0; channel < totalNumInputChannels; ++channel)
        {
            buffer.addFrom(channel, 0, bandBuffers[i], channel, 0, buffer.getNumSamples());
        }
    }
}

juce::AudioProcessorEditor* MultibandPluginHostProcessor::createEditor()
{
    return new MultibandPluginHostEditor(*this);
}

bool MultibandPluginHostProcessor::hasEditor() const
{
    return true;
}

const juce::String MultibandPluginHostProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MultibandPluginHostProcessor::acceptsMidi() const
{
    return false;
}

bool MultibandPluginHostProcessor::producesMidi() const
{
    return false;
}

bool MultibandPluginHostProcessor::isMidiEffect() const
{
    return false;
}

double MultibandPluginHostProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MultibandPluginHostProcessor::getNumPrograms()
{
    return 1;
}

int MultibandPluginHostProcessor::getCurrentProgram()
{
    return 0;
}

void MultibandPluginHostProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String MultibandPluginHostProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void MultibandPluginHostProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void MultibandPluginHostProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());

    auto pluginStates = pluginHostManager.getPluginStates();
    for (int i = 0; i < numBands; ++i)
    {
        if (pluginStates[i].getSize() > 0)
        {
            xml->setAttribute("plugin" + juce::String(i), pluginStates[i].toBase64Encoding());
        }
    }

    copyXmlToBinary(*xml, destData);
}

void MultibandPluginHostProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
    {
        if (xmlState->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
        }

        for (int i = 0; i < numBands; ++i)
        {
            auto pluginStateStr = xmlState->getStringAttribute("plugin" + juce::String(i));
            if (pluginStateStr.isNotEmpty())
            {
                juce::MemoryBlock mb;
                mb.fromBase64Encoding(pluginStateStr);
                pluginHostManager.setPluginState(i, mb);
            }
        }
    }
}

void MultibandPluginHostProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    if (parameterID.startsWith("crossover") && parameterID.endsWith("_freq"))
    {
        int crossoverIndex = parameterID.substring(9, 10).getIntValue();
        crossover.setCrossoverFrequency(crossoverIndex, newValue);
    }
    else if (parameterID == "overlap")
    {
        overlapEnabled.store(newValue > 0.5f);
    }
}

float MultibandPluginHostProcessor::getCrossoverFrequency(int crossoverIndex) const
{
    if (crossoverIndex >= 0 && crossoverIndex < numBands - 1)
        return *apvts.getRawParameterValue("crossover" + juce::String(crossoverIndex) + "_freq");
    return 1000.0f;
}

void MultibandPluginHostProcessor::setCrossoverFrequency(int crossoverIndex, float frequency)
{
    if (crossoverIndex >= 0 && crossoverIndex < numBands - 1)
    {
        if (auto* param = apvts.getParameter("crossover" + juce::String(crossoverIndex) + "_freq"))
        {
            param->setValueNotifyingHost(param->convertTo0to1(frequency));
        }
    }
}

float MultibandPluginHostProcessor::getBandGain(int bandIndex) const
{
    return *apvts.getRawParameterValue("band" + juce::String(bandIndex) + "_gain");
}

void MultibandPluginHostProcessor::setBandGain(int bandIndex, float gainDb)
{
    if (auto* param = apvts.getParameter("band" + juce::String(bandIndex) + "_gain"))
    {
        param->setValueNotifyingHost(param->convertTo0to1(gainDb));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MultibandPluginHostProcessor();
}
