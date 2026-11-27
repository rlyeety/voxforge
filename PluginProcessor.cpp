#include "PluginProcessor.h"
#include <cmath>

namespace
{
    float linearToDb(float value)
    {
        return value > 1.0e-6f ? juce::Decibels::gainToDecibels(value) : -100.0f;
    }
}

class VoxForgeAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit VoxForgeAudioProcessorEditor(VoxForgeAudioProcessor& p)
        : AudioProcessorEditor(&p), processor(p)
    {
        setSize(760, 440);
        startTimerHz(30);

        addAndMakeVisible(cleanupSectionBtn);
        addAndMakeVisible(toneDynamicsSectionBtn);

        cleanupSectionBtn.setRadioGroupId(1);
        toneDynamicsSectionBtn.setRadioGroupId(1);
        cleanupSectionBtn.setToggleState(true, juce::dontSendNotification);

        cleanupSectionBtn.onClick = [this] { activeTab = 0; updateVisibleControls(); repaint(); };
        toneDynamicsSectionBtn.onClick = [this] { activeTab = 1; updateVisibleControls(); repaint(); };

        setupKnob(hpfSlider, hpfLabel, "HPF (Hz)", "hpfHz");
        setupKnob(lpfSlider, lpfLabel, "LPF (Hz)", "lpfHz");
        setupKnob(driveSlider, driveLabel, "Vocal Drive", "driveDb");
        setupKnob(threshSlider, threshLabel, "Comp Thresh", "compThreshDb");
        setupKnob(ratioSlider, ratioLabel, "Comp Ratio", "compRatio");
        setupKnob(deessFreqSlider, deessFreqLabel, "De-Ess Hz", "deessFreqHz");
        setupKnob(deessAmtSlider, deessAmtLabel, "De-Ess Amt", "deessAmountDb");
        setupKnob(outGainSlider, outGainLabel, "Output dB", "outputGainDb");

        updateVisibleControls();
    }

    ~VoxForgeAudioProcessorEditor() override
    {
        stopTimer();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff14171d));

        g.setColour(juce::Colour(0xff1e242d));
        g.fillRect(0, 0, getWidth(), 54);

        g.setColour(juce::Colour(0xfff59e0b));
        g.setFont(juce::Font(22.0f, juce::Font::bold));
        g.drawText("VOXFORGE", 20, 12, 180, 30, juce::Justification::left);

        g.setColour(juce::Colour(0xff94a3b8));
        g.setFont(juce::Font(12.0f));
        g.drawText("VOCAL VST3 CHANNEL STRIP", 145, 18, 220, 20, juce::Justification::left);

        auto panel = getLocalBounds().reduced(16).withTrimmedTop(52).withTrimmedBottom(48);
        g.setColour(juce::Colour(0xff1b2028));
        g.fillRoundedRectangle(panel.toFloat(), 10.0f);

        g.setColour(juce::Colour(0xff2c3545));
        g.drawRoundedRectangle(panel.toFloat(), 10.0f, 1.0f);

        auto meterArea = getLocalBounds().removeFromBottom(36).reduced(16, 8);
        drawMeter(g, meterArea.removeFromLeft(meterArea.getWidth() / 2 - 8), "IN", inDb);
        meterArea.removeFromLeft(16);
        drawMeter(g, meterArea, "OUT", outDb);
    }

    void resized() override
    {
        cleanupSectionBtn.setBounds(380, 12, 175, 30);
        toneDynamicsSectionBtn.setBounds(565, 12, 175, 30);

        auto area = getLocalBounds().reduced(32).withTrimmedTop(68).withTrimmedBottom(52);
        const int cols = 4;
        const int colW = area.getWidth() / cols;
        const int rowH = area.getHeight() / 2;

        std::vector<juce::Slider*> activeSliders = (activeTab == 0)
            ? std::vector<juce::Slider*> { &hpfSlider, &lpfSlider, &deessFreqSlider, &deessAmtSlider }
            : std::vector<juce::Slider*> { &driveSlider, &threshSlider, &ratioSlider, &outGainSlider };

        std::vector<juce::Label*> activeLabels = (activeTab == 0)
            ? std::vector<juce::Label*> { &hpfLabel, &lpfLabel, &deessFreqLabel, &deessAmtLabel }
            : std::vector<juce::Label*> { &driveLabel, &threshLabel, &ratioLabel, &outGainLabel };

        for (size_t i = 0; i < activeSliders.size(); ++i)
        {
            auto cell = juce::Rectangle<int>(
                area.getX() + static_cast<int>(i) * colW,
                area.getY(),
                colW,
                rowH).reduced(12);

            activeLabels[i]->setBounds(cell.removeFromTop(24));
            activeSliders[i]->setBounds(cell);
        }
    }

private:
    void timerCallback() override
    {
        inDb = processor.inputLevelDb.load();
        outDb = processor.outputLevelDb.load();
        repaint(0, getHeight() - 42, getWidth(), 42);
    }

    void setupKnob(juce::Slider& slider, juce::Label& label,
                   const juce::String& text, const juce::String& paramId)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 22);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xfff59e0b));
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff334155));
        slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xfffef3c7));
        addChildComponent(slider);

        label.setText(text, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xffe2e8f0));
        label.setFont(juce::Font(14.0f, juce::Font::bold));
        addChildComponent(label);

        attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.apvts, paramId, slider));
    }

    void updateVisibleControls()
    {
        const bool isCleanup = (activeTab == 0);

        for (auto* s : { &hpfSlider, &lpfSlider, &deessFreqSlider, &deessAmtSlider })
            s->setVisible(isCleanup);
        for (auto* l : { &hpfLabel, &lpfLabel, &deessFreqLabel, &deessAmtLabel })
            l->setVisible(isCleanup);

        for (auto* s : { &driveSlider, &threshSlider, &ratioSlider, &outGainSlider })
            s->setVisible(!isCleanup);
        for (auto* l : { &driveLabel, &threshLabel, &ratioLabel, &outGainLabel })
            l->setVisible(!isCleanup);

        resized();
    }

    void drawMeter(juce::Graphics& g, juce::Rectangle<int> bounds,
                   const juce::String& name, float db)
    {
        g.setColour(juce::Colour(0xff0f172a));
        g.fillRoundedRectangle(bounds.toFloat(), 4.0f);

        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        auto fill = bounds.reduced(2);
        fill.setWidth(static_cast<int>(fill.getWidth() * norm));

        g.setColour(norm > 0.9f ? juce::Colour(0xffef4444) : juce::Colour(0xff10b981));
        g.fillRoundedRectangle(fill.toFloat(), 3.0f);

        g.setColour(juce::Colours::white);
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText(name + ": " + juce::String(db, 1) + " dB", bounds.reduced(8, 0),
                   juce::Justification::centredLeft);
    }

    VoxForgeAudioProcessor& processor;
    int activeTab = 0;
    float inDb = -100.0f;
    float outDb = -100.0f;

    juce::TextButton cleanupSectionBtn { "1. Cleanup & De-Ess" };
    juce::TextButton toneDynamicsSectionBtn { "2. Tone & Dynamics" };

    juce::Slider hpfSlider, lpfSlider, driveSlider, threshSlider, ratioSlider, deessFreqSlider, deessAmtSlider, outGainSlider;
    juce::Label hpfLabel, lpfLabel, driveLabel, threshLabel, ratioLabel, deessFreqLabel, deessAmtLabel, outGainLabel;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
};

VoxForgeAudioProcessor::VoxForgeAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    hpfParam = apvts.getRawParameterValue("hpfHz");
    lpfParam = apvts.getRawParameterValue("lpfHz");
    driveParam = apvts.getRawParameterValue("driveDb");
    compThreshParam = apvts.getRawParameterValue("compThreshDb");
    compRatioParam = apvts.getRawParameterValue("compRatio");
    deessFreqParam = apvts.getRawParameterValue("deessFreqHz");
    deessAmountParam = apvts.getRawParameterValue("deessAmountDb");
    outGainParam = apvts.getRawParameterValue("outputGainDb");
}

juce::AudioProcessorValueTreeState::ParameterLayout VoxForgeAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "hpfHz", "HPF Frequency",
        juce::NormalisableRange<float>(20.0f, 300.0f, 1.0f, 0.5f), 85.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "lpfHz", "LPF Frequency",
        juce::NormalisableRange<float>(4000.0f, 20000.0f, 10.0f, 0.5f), 18000.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "driveDb", "Vocal Drive",
        juce::NormalisableRange<float>(0.0f, 24.0f, 0.1f), 2.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "compThreshDb", "Compressor Threshold",
        juce::NormalisableRange<float>(-48.0f, 0.0f, 0.1f), -18.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "compRatio", "Compressor Ratio",
        juce::NormalisableRange<float>(1.0f, 12.0f, 0.1f), 3.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "deessFreqHz", "De-Esser Frequency",
        juce::NormalisableRange<float>(3500.0f, 10500.0f, 10.0f), 6500.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "deessAmountDb", "De-Esser Amount",
        juce::NormalisableRange<float>(0.0f, 18.0f, 0.1f), 4.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "outputGainDb", "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    return { params.begin(), params.end() };
}

bool VoxForgeAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo();
}

void VoxForgeAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32>(samplesPerBlock), 2 };

    hpFilter.prepare(spec);
    lpFilter.prepare(spec);
    sibilanceBandFilter.prepare(spec);
    sibilanceRestFilter.prepare(spec);

    vocalCompressor.prepare(spec);
    vocalCompressor.setAttack(12.0f);
    vocalCompressor.setRelease(110.0f);

    outputGain.prepare(spec);
    outputGain.setRampDurationSeconds(0.02);

    lastHpFreq = -1.0;
    lastLpFreq = -1.0;
    lastSibFreq = -1.0;
    sibEnvelope = 0.0f;
}

void VoxForgeAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0 || numSamples == 0)
        return;

    float inPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        inPeak = juce::jmax(inPeak, buffer.getMagnitude(ch, 0, numSamples));
    inputLevelDb.store(linearToDb(inPeak));

    const double hpFreq = static_cast<double>(hpfParam->load());
    if (std::abs(hpFreq - lastHpFreq) > 0.5)
    {
        *hpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, hpFreq, 0.707f);
        lastHpFreq = hpFreq;
    }

    const double lpFreq = static_cast<double>(lpfParam->load());
    if (std::abs(lpFreq - lastLpFreq) > 1.0)
    {
        *lpFilter.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(currentSampleRate, lpFreq, 0.707f);
        lastLpFreq = lpFreq;
    }

    const double sibFreq = static_cast<double>(deessFreqParam->load());
    if (std::abs(sibFreq - lastSibFreq) > 2.0)
    {
        *sibilanceBandFilter.state = *juce::dsp::IIR::Coefficients<float>::makeBandPass(currentSampleRate, sibFreq, 2.2f);
        *sibilanceRestFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(currentSampleRate, sibFreq, 0.707f);
        lastSibFreq = sibFreq;
    }

    juce::dsp::AudioBlock<float> block(buffer);
    hpFilter.process(juce::dsp::ProcessContextReplacing<float>(block));
    lpFilter.process(juce::dsp::ProcessContextReplacing<float>(block));

    const float sibMaxCutDb = deessAmountParam->load();
    if (sibMaxCutDb > 0.05f)
    {
        juce::AudioBuffer<float> sibBuffer(numChannels, numSamples);
        for (int ch = 0; ch < numChannels; ++ch)
            sibBuffer.copyFrom(ch, 0, buffer, ch, 0, numSamples);

        juce::dsp::AudioBlock<float> sibBlock(sibBuffer);
        sibilanceBandFilter.process(juce::dsp::ProcessContextReplacing<float>(sibBlock));

        const float attackCoeff = std::exp(-1.0f / (0.003f * static_cast<float>(currentSampleRate)));
        const float releaseCoeff = std::exp(-1.0f / (0.045f * static_cast<float>(currentSampleRate)));
        const float sibThresh = 0.08f;

        for (int s = 0; s < numSamples; ++s)
        {
            float samplePeak = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                samplePeak = juce::jmax(samplePeak, std::abs(sibBuffer.getSample(ch, s)));

            const float coeff = (samplePeak > sibEnvelope) ? attackCoeff : releaseCoeff;
            sibEnvelope = coeff * sibEnvelope + (1.0f - coeff) * samplePeak;

            float reductionGain = 1.0f;
            if (sibEnvelope > sibThresh)
            {
                const float excess = juce::jlimit(0.0f, 1.0f, (sibEnvelope - sibThresh) / 0.25f);
                reductionGain = juce::Decibels::decibelsToGain(-sibMaxCutDb * excess);
            }

            for (int ch = 0; ch < numChannels; ++ch)
            {
                const float dry = buffer.getSample(ch, s);
                const float sib = sibBuffer.getSample(ch, s);
                const float nonSib = dry - sib;
                buffer.setSample(ch, s, nonSib + sib * reductionGain);
            }
        }
    }

    const float driveGain = juce::Decibels::decibelsToGain(driveParam->load());
    if (driveGain > 1.001f)
    {
        const float norm = std::tanh(driveGain);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int s = 0; s < numSamples; ++s)
                data[s] = std::tanh(data[s] * driveGain) / (norm > 0.0f ? norm : 1.0f);
        }
    }

    vocalCompressor.setThreshold(compThreshParam->load());
    vocalCompressor.setRatio(compRatioParam->load());
    vocalCompressor.process(juce::dsp::ProcessContextReplacing<float>(block));

    outputGain.setGainDecibels(outGainParam->load());
    outputGain.process(juce::dsp::ProcessContextReplacing<float>(block));

    float outPeak = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
        outPeak = juce::jmax(outPeak, buffer.getMagnitude(ch, 0, numSamples));
    outputLevelDb.store(linearToDb(outPeak));
}

juce::AudioProcessorEditor* VoxForgeAudioProcessor::createEditor()
{
    return new VoxForgeAudioProcessorEditor(*this);
}

void VoxForgeAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VoxForgeAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoxForgeAudioProcessor();
}
