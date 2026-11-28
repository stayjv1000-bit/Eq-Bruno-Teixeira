#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
juce::String extraId(int index, const char* suffix)
{
    return "point" + juce::String(index + 1) + suffix;
}
}

BrunoEQAudioProcessor::BrunoEQAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                    .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (auto& values : lastExtra_) values = { -999.0f, -999.0f, -999.0f };
}

juce::AudioProcessorValueTreeState::ParameterLayout BrunoEQAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    auto gain = juce::NormalisableRange<float>(-12.0f, 12.0f, 0.01f);
    layout.add(std::make_unique<Float>("lowGain", "Bass", gain, 0.0f));
    layout.add(std::make_unique<Float>("midGain", "Mid", gain, 0.0f));
    layout.add(std::make_unique<Float>("highGain", "Treble", gain, 0.0f));
    layout.add(std::make_unique<Float>("outputGain", "Output", gain, 0.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));
    for (int i = 0; i < extraBandCount; ++i)
    {
        const auto index = i + 1;
        layout.add(std::make_unique<juce::AudioParameterBool>(extraId(i, "Active"), "Point " + juce::String(index) + " active", false));
        juce::NormalisableRange<float> frequency(20.0f, 20000.0f, 1.0f, 0.25f);
        layout.add(std::make_unique<Float>(extraId(i, "Freq"), "Point " + juce::String(index) + " frequency", frequency, 1000.0f));
        layout.add(std::make_unique<Float>(extraId(i, "Gain"), "Point " + juce::String(index) + " gain", gain, 0.0f));
        juce::NormalisableRange<float> qRange(0.1f, 10.0f, 0.01f, 0.5f);
        layout.add(std::make_unique<Float>(extraId(i, "Q"), "Point " + juce::String(index) + " Q", qRange, 1.0f));
    }
    return layout;
}

bool BrunoEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return (output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo())
        && output == layouts.getMainInputChannelSet();
}

void BrunoEQAudioProcessor::prepareToPlay(double sampleRate, int)
{
    sampleRate_ = sampleRate;
    for (auto& band : fixedFilters_) for (auto& channel : band) channel.reset();
    for (auto& band : extraFilters_) for (auto& channel : band) channel.reset();
    updateFilters();
}

void BrunoEQAudioProcessor::releaseResources() {}

float BrunoEQAudioProcessor::value(juce::AudioProcessorValueTreeState& state, const juce::String& id)
{
    if (auto* parameter = state.getRawParameterValue(id)) return parameter->load();
    return 0.0f;
}

void BrunoEQAudioProcessor::Biquad::set(double nb0, double nb1, double nb2, double na0, double na1, double na2)
{
    if (na0 == 0.0) return;
    const auto inv = 1.0 / na0;
    b0 = nb0 * inv; b1 = nb1 * inv; b2 = nb2 * inv;
    a1 = na1 * inv; a2 = na2 * inv;
}

float BrunoEQAudioProcessor::Biquad::process(float input)
{
    const auto output = b0 * input + z1;
    z1 = b1 * input - a1 * output + z2;
    z2 = b2 * input - a2 * output;
    return static_cast<float>(output);
}

void BrunoEQAudioProcessor::makeBell(Biquad& filter, double frequency, double gainDb, double q, double rate)
{
    const auto w = juce::MathConstants<double>::twoPi * juce::jlimit(10.0, rate * 0.49, frequency) / rate;
    const auto a = std::pow(10.0, gainDb / 40.0), alpha = std::sin(w) / (2.0 * juce::jmax(0.1, q));
    filter.set(1.0 + alpha * a, -2.0 * std::cos(w), 1.0 - alpha * a,
               1.0 + alpha / a, -2.0 * std::cos(w), 1.0 - alpha / a);
}

void BrunoEQAudioProcessor::makeShelf(Biquad& filter, double frequency, double gainDb, double slope, double rate, bool high)
{
    const auto w = juce::MathConstants<double>::twoPi * juce::jlimit(10.0, rate * 0.49, frequency) / rate;
    const auto cs = std::cos(w), sn = std::sin(w), a = std::pow(10.0, gainDb / 40.0);
    const auto alpha = sn * 0.5 * std::sqrt((a + 1.0 / a) * (1.0 / slope - 1.0) + 2.0);
    const auto beta = 2.0 * std::sqrt(a) * alpha;
    if (!high)
        filter.set(a * ((a + 1) - (a - 1) * cs + beta), 2 * a * ((a - 1) - (a + 1) * cs), a * ((a + 1) - (a - 1) * cs - beta),
                   (a + 1) + (a - 1) * cs + beta, -2 * ((a - 1) + (a + 1) * cs), (a + 1) + (a - 1) * cs - beta);
    else
        filter.set(a * ((a + 1) + (a - 1) * cs + beta), -2 * a * ((a - 1) + (a + 1) * cs), a * ((a + 1) + (a - 1) * cs - beta),
                   (a + 1) - (a - 1) * cs + beta, 2 * ((a - 1) - (a + 1) * cs), (a + 1) - (a - 1) * cs - beta);
}

void BrunoEQAudioProcessor::updateFilters()
{
    const std::array<float, 3> gains { value(parameters, "lowGain"), value(parameters, "midGain"), value(parameters, "highGain") };
    if (gains[0] != lastFixed_[0] || gains[1] != lastFixed_[1] || gains[2] != lastFixed_[2])
    {
        for (int ch = 0; ch < 2; ++ch)
        {
            makeShelf(fixedFilters_[0][ch], 120.0, gains[0], 1.0, sampleRate_, false);
            makeBell (fixedFilters_[1][ch], 1000.0, gains[1], 0.707, sampleRate_);
            makeShelf(fixedFilters_[2][ch], 8000.0, gains[2], 1.0, sampleRate_, true);
        }
        lastFixed_ = gains;
    }
    for (int i = 0; i < extraBandCount; ++i)
    {
        const auto active = value(parameters, extraId(i, "Active")) >= 0.5f;
        if (active != lastExtraActive_[(size_t)i])
        {
            for (auto& channel : extraFilters_[(size_t)i]) channel.reset();
            lastExtraActive_[(size_t)i] = active;
        }
        const auto frequency = value(parameters, extraId(i, "Freq"));
        const auto gain = value(parameters, extraId(i, "Gain"));
        const auto q = value(parameters, extraId(i, "Q"));
        if (frequency != lastExtra_[i][0] || gain != lastExtra_[i][1] || q != lastExtra_[i][2])
        {
            for (auto& channel : extraFilters_[i]) makeBell(channel, frequency, gain, q, sampleRate_);
            lastExtra_[i] = { frequency, gain, q };
        }
    }
}

void BrunoEQAudioProcessor::AudioSampleFifo::write(float sample)
{
    int start1, size1, start2, size2;
    fifo.prepareToWrite(1, start1, size1, start2, size2);
    if (size1 > 0) data[(size_t) start1] = sample;
    else if (size2 > 0) data[(size_t) start2] = sample;
    else return;
    fifo.finishedWrite(size1 + size2);
}

int BrunoEQAudioProcessor::AudioSampleFifo::read(float* destination, int count)
{
    int start1, size1, start2, size2;
    fifo.prepareToRead(count, start1, size1, start2, size2);
    std::copy_n(data.data() + start1, size1, destination);
    std::copy_n(data.data() + start2, size2, destination + size1);
    fifo.finishedRead(size1 + size2);
    return size1 + size2;
}

void BrunoEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const auto channels = juce::jmin(2, buffer.getNumChannels());
    const auto samples = buffer.getNumSamples();
    const auto bypass = value(parameters, "bypass") >= 0.5f;
    const auto output = juce::Decibels::decibelsToGain(value(parameters, "outputGain"));
    if (!bypass)
    {
        updateFilters();
        std::array<bool, extraBandCount> activeBands {};
        for (int band = 0; band < extraBandCount; ++band)
            activeBands[(size_t)band] = value(parameters, extraId(band, "Active")) >= 0.5f;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int n = 0; n < samples; ++n)
            {
                auto sample = data[n];
                for (int band = 0; band < 3; ++band) sample = fixedFilters_[band][ch].process(sample);
                for (int band = 0; band < extraBandCount; ++band)
                    if (activeBands[(size_t)band]) sample = extraFilters_[band][ch].process(sample);
                data[n] = sample * output;
            }
        }
    }
    for (int n = 0; n < samples; ++n)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch) mono += buffer.getReadPointer(ch)[n];
        audioSampleFifo_.write(channels > 0 ? mono / static_cast<float>(channels) : 0.0f);
    }
}

juce::AudioProcessorEditor* BrunoEQAudioProcessor::createEditor() { return new BrunoEQAudioProcessorEditor(*this); }
void BrunoEQAudioProcessor::getStateInformation(juce::MemoryBlock& dest) { auto state = parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml, dest); }
void BrunoEQAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BrunoEQAudioProcessor(); }

