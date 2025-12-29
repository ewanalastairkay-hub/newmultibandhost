#include "MultibandCrossover.h"

void MultibandCrossover::prepare(double sampleRate, int samplesPerBlock, int numChannels)
{
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    currentNumChannels = numChannels;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(numChannels);

    for (int i = 0; i < numCrossovers; ++i)
    {
        lowpassFilters[i].prepare(spec);
        highpassFilters[i].prepare(spec);
        apLowpassFilters[i].prepare(spec);
        apHighpassFilters[i].prepare(spec);
        
        lowpassFilters[i].setType(juce::dsp::LinkwitzRileyFilterType::lowpass);
        highpassFilters[i].setType(juce::dsp::LinkwitzRileyFilterType::highpass);
        apLowpassFilters[i].setType(juce::dsp::LinkwitzRileyFilterType::allpass);
        apHighpassFilters[i].setType(juce::dsp::LinkwitzRileyFilterType::allpass);
        
        tempBuffers[i].setSize(numChannels, samplesPerBlock);
    }

    updateFilters();
}

void MultibandCrossover::process(const juce::AudioBuffer<float>& input,
                                  std::array<juce::AudioBuffer<float>, numBands>& bandBuffers,
                                  bool overlapMode)
{
    if (overlapMode)
    {
        for (int i = 0; i < numBands; ++i)
        {
            bandBuffers[i].makeCopyOf(input, true);
        }

        for (int i = 0; i < numCrossovers; ++i)
        {
            juce::dsp::AudioBlock<float> lowBlock(bandBuffers[i]);
            juce::dsp::ProcessContextReplacing<float> lowContext(lowBlock);
            lowpassFilters[i].process(lowContext);

            juce::dsp::AudioBlock<float> highBlock(bandBuffers[i + 1]);
            juce::dsp::ProcessContextReplacing<float> highContext(highBlock);
            highpassFilters[i].process(highContext);
        }
    }
    else
    {
        tempBuffers[0].makeCopyOf(input, true);
        
        bandBuffers[0].makeCopyOf(input, true);
        juce::dsp::AudioBlock<float> band0Block(bandBuffers[0]);
        juce::dsp::ProcessContextReplacing<float> band0Context(band0Block);
        lowpassFilters[0].process(band0Context);
        
        juce::dsp::AudioBlock<float> temp0Block(tempBuffers[0]);
        juce::dsp::ProcessContextReplacing<float> temp0Context(temp0Block);
        highpassFilters[0].process(temp0Context);
        
        tempBuffers[1].makeCopyOf(tempBuffers[0], true);
        
        bandBuffers[1].makeCopyOf(tempBuffers[0], true);
        juce::dsp::AudioBlock<float> band1Block(bandBuffers[1]);
        juce::dsp::ProcessContextReplacing<float> band1Context(band1Block);
        lowpassFilters[1].process(band1Context);
        
        juce::dsp::AudioBlock<float> temp1Block(tempBuffers[1]);
        juce::dsp::ProcessContextReplacing<float> temp1Context(temp1Block);
        highpassFilters[1].process(temp1Context);
        
        tempBuffers[2].makeCopyOf(tempBuffers[1], true);
        
        bandBuffers[2].makeCopyOf(tempBuffers[1], true);
        juce::dsp::AudioBlock<float> band2Block(bandBuffers[2]);
        juce::dsp::ProcessContextReplacing<float> band2Context(band2Block);
        lowpassFilters[2].process(band2Context);
        
        juce::dsp::AudioBlock<float> temp2Block(tempBuffers[2]);
        juce::dsp::ProcessContextReplacing<float> temp2Context(temp2Block);
        highpassFilters[2].process(temp2Context);
        
        bandBuffers[3].makeCopyOf(tempBuffers[2], true);
    }
}

void MultibandCrossover::setCrossoverFrequency(int crossoverIndex, float frequency)
{
    if (crossoverIndex >= 0 && crossoverIndex < numCrossovers)
    {
        crossoverFrequencies[crossoverIndex] = juce::jlimit(20.0f, 20000.0f, frequency);
        updateFilters();
    }
}

float MultibandCrossover::getCrossoverFrequency(int crossoverIndex) const
{
    if (crossoverIndex >= 0 && crossoverIndex < numCrossovers)
    {
        return crossoverFrequencies[crossoverIndex];
    }
    return 1000.0f;
}

void MultibandCrossover::updateFilters()
{
    for (int i = 0; i < numCrossovers; ++i)
    {
        lowpassFilters[i].setCutoffFrequency(crossoverFrequencies[i]);
        highpassFilters[i].setCutoffFrequency(crossoverFrequencies[i]);
        apLowpassFilters[i].setCutoffFrequency(crossoverFrequencies[i]);
        apHighpassFilters[i].setCutoffFrequency(crossoverFrequencies[i]);
    }
}
