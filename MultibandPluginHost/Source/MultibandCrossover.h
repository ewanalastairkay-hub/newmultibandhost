#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>

class MultibandCrossover
{
public:
    static constexpr int numBands = 4;
    static constexpr int numCrossovers = numBands - 1;

    MultibandCrossover() = default;

    void prepare(double sampleRate, int samplesPerBlock, int numChannels);
    void process(const juce::AudioBuffer<float>& input,
                 std::array<juce::AudioBuffer<float>, numBands>& bandBuffers,
                 bool overlapMode);
    void setCrossoverFrequency(int crossoverIndex, float frequency);
    float getCrossoverFrequency(int crossoverIndex) const;

private:
    using Filter = juce::dsp::LinkwitzRileyFilter<float>;

    std::array<Filter, numCrossovers> lowpassFilters;
    std::array<Filter, numCrossovers> highpassFilters;
    
    std::array<Filter, numCrossovers> apLowpassFilters;
    std::array<Filter, numCrossovers> apHighpassFilters;

    std::array<float, numCrossovers> crossoverFrequencies{250.0f, 1000.0f, 4000.0f};

    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    int currentNumChannels = 2;

    std::array<juce::AudioBuffer<float>, numCrossovers> tempBuffers;

    void updateFilters();
};
