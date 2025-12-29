#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>

class PluginHostManager
{
public:
    static constexpr int numBands = 4;

    PluginHostManager();
    ~PluginHostManager();

    void scanForPlugins(const juce::File& directory);
    void scanDefaultLocations();

    const juce::KnownPluginList& getKnownPlugins() const { return knownPlugins; }
    juce::KnownPluginList& getKnownPlugins() { return knownPlugins; }

    bool loadPluginForBand(int bandIndex, const juce::PluginDescription& description);
    void removePluginFromBand(int bandIndex);
    juce::AudioPluginInstance* getPluginForBand(int bandIndex) const;
    const juce::PluginDescription* getPluginDescriptionForBand(int bandIndex) const;

    void prepareAll(double sampleRate, int samplesPerBlock, int numChannels);
    void releaseAll();
    void processPluginForBand(int bandIndex, juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    std::array<juce::MemoryBlock, numBands> getPluginStates() const;
    void setPluginState(int bandIndex, const juce::MemoryBlock& state);

    juce::AudioPluginFormatManager& getFormatManager() { return formatManager; }

    std::function<void()> onPluginListChanged;

private:
    juce::AudioPluginFormatManager formatManager;
    juce::KnownPluginList knownPlugins;

    struct BandPlugin
    {
        std::unique_ptr<juce::AudioPluginInstance> instance;
        juce::PluginDescription description;
    };

    std::array<BandPlugin, numBands> bandPlugins;

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int currentNumChannels = 2;
};
