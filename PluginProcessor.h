#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <atomic>

class VoxForgeAudioProcessor : public juce::AudioProcessor
{
public:
    VoxForgeAudioProcessor();
    ~VoxForgeAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    std::atomic<float> inputLevelDb { -100.0f };
    std::atomic<float> outputLevelDb { -100.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    using FilterBand = juce::dsp::ProcessorDuplicator<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Coefficients<float>>;

    FilterBand hpFilter;
    FilterBand lpFilter;
    FilterBand sibilanceBandFilter;
    FilterBand sibilanceRestFilter;

    juce::dsp::Compressor<float> vocalCompressor;
    juce::dsp::Gain<float> outputGain;

    double currentSampleRate = 44100.0;
    double lastHpFreq = -1.0;
    double lastLpFreq = -1.0;
    double lastSibFreq = -1.0;
    float sibEnvelope = 0.0f;

    std::atomic<float>* hpfParam = nullptr;
    std::atomic<float>* lpfParam = nullptr;
    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* compThreshParam = nullptr;
    std::atomic<float>* compRatioParam = nullptr;
    std::atomic<float>* deessFreqParam = nullptr;
    std::atomic<float>* deessAmountParam = nullptr;
    std::atomic<float>* outGainParam = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VoxForgeAudioProcessor)
};
