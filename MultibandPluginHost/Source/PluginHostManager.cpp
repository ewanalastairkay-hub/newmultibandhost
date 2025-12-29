#include "PluginHostManager.h"

PluginHostManager::PluginHostManager()
{
#if JUCE_PLUGINHOST_VST3
    formatManager.addFormat(new juce::VST3PluginFormat());
#endif
}

PluginHostManager::~PluginHostManager()
{
    for (auto& bp : bandPlugins)
    {
        bp.instance.reset();
    }
}

void PluginHostManager::scanForPlugins(const juce::File& directory)
{
    for (auto* format : formatManager.getFormats())
    {
        juce::PluginDirectoryScanner scanner(
            knownPlugins,
            *format,
            juce::FileSearchPath(directory.getFullPathName()),
            true,
            juce::File()
        );

        juce::String pluginName;
        while (scanner.scanNextFile(true, pluginName))
        {
        }
    }

    if (onPluginListChanged)
        onPluginListChanged();
}

void PluginHostManager::scanDefaultLocations()
{
    juce::FileSearchPath defaultPaths;

#if JUCE_WINDOWS
    defaultPaths.add(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory)
                     .getChildFile("VST3"));
    defaultPaths.add(juce::File("C:/Program Files/Common Files/VST3"));
#elif JUCE_MAC
    defaultPaths.add(juce::File("/Library/Audio/Plug-Ins/VST3"));
    defaultPaths.add(juce::File("~/Library/Audio/Plug-Ins/VST3"));
#else
    defaultPaths.add(juce::File("/usr/lib/vst3"));
    defaultPaths.add(juce::File("/usr/local/lib/vst3"));
    defaultPaths.add(juce::File("~/.vst3"));
    defaultPaths.add(juce::File("/usr/lib/lv2"));
    defaultPaths.add(juce::File("/usr/local/lib/lv2"));
    defaultPaths.add(juce::File("~/.lv2"));
#endif

    for (int i = 0; i < defaultPaths.getNumPaths(); ++i)
    {
        auto path = defaultPaths[i];
        if (path.exists())
        {
            scanForPlugins(path);
        }
    }
}

bool PluginHostManager::loadPluginForBand(int bandIndex, const juce::PluginDescription& description)
{
    if (bandIndex < 0 || bandIndex >= numBands)
        return false;

    juce::String errorMessage;
    auto plugin = formatManager.createPluginInstance(
        description,
        currentSampleRate,
        currentBlockSize,
        errorMessage
    );

    if (plugin == nullptr)
    {
        DBG("Failed to load plugin: " + errorMessage);
        return false;
    }

    plugin->prepareToPlay(currentSampleRate, currentBlockSize);

    bandPlugins[bandIndex].instance = std::move(plugin);
    bandPlugins[bandIndex].description = description;

    if (onPluginListChanged)
        onPluginListChanged();

    return true;
}

void PluginHostManager::removePluginFromBand(int bandIndex)
{
    if (bandIndex >= 0 && bandIndex < numBands)
    {
        if (bandPlugins[bandIndex].instance)
        {
            bandPlugins[bandIndex].instance->releaseResources();
            bandPlugins[bandIndex].instance.reset();
            bandPlugins[bandIndex].description = {};
        }

        if (onPluginListChanged)
            onPluginListChanged();
    }
}

juce::AudioPluginInstance* PluginHostManager::getPluginForBand(int bandIndex) const
{
    if (bandIndex >= 0 && bandIndex < numBands)
    {
        return bandPlugins[bandIndex].instance.get();
    }
    return nullptr;
}

const juce::PluginDescription* PluginHostManager::getPluginDescriptionForBand(int bandIndex) const
{
    if (bandIndex >= 0 && bandIndex < numBands && bandPlugins[bandIndex].instance)
    {
        return &bandPlugins[bandIndex].description;
    }
    return nullptr;
}

void PluginHostManager::prepareAll(double sampleRate, int samplesPerBlock, int numChannels)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    currentNumChannels = numChannels;

    for (auto& bp : bandPlugins)
    {
        if (bp.instance)
        {
            bp.instance->prepareToPlay(sampleRate, samplesPerBlock);
        }
    }
}

void PluginHostManager::releaseAll()
{
    for (auto& bp : bandPlugins)
    {
        if (bp.instance)
        {
            bp.instance->releaseResources();
        }
    }
}

void PluginHostManager::processPluginForBand(int bandIndex, juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    if (bandIndex >= 0 && bandIndex < numBands)
    {
        if (auto* plugin = bandPlugins[bandIndex].instance.get())
        {
            plugin->processBlock(buffer, midi);
        }
    }
}

std::array<juce::MemoryBlock, PluginHostManager::numBands> PluginHostManager::getPluginStates() const
{
    std::array<juce::MemoryBlock, numBands> states;

    for (int i = 0; i < numBands; ++i)
    {
        if (bandPlugins[i].instance)
        {
            bandPlugins[i].instance->getStateInformation(states[i]);
        }
    }

    return states;
}

void PluginHostManager::setPluginState(int bandIndex, const juce::MemoryBlock& state)
{
    if (bandIndex >= 0 && bandIndex < numBands && bandPlugins[bandIndex].instance)
    {
        bandPlugins[bandIndex].instance->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
    }
}
