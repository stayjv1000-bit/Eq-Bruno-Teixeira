#pragma once
#include <JuceHeader.h>
#include <array>

class BrunoEQAudioProcessor final : public juce::AudioProcessor
{
public:
    static constexpr int extraBandCount = 6;
    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    double getCurrentSampleRate() const { return sampleRate_; }

    BrunoEQAudioProcessor();
    ~BrunoEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Bruno EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    int pullSpectrumSamples(float* destination, int count) { return spectrumFifo_.read(destination, count); }

private:
    struct Biquad
    {
        double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
        double z1 = 0.0, z2 = 0.0;
        void set(double nb0, double nb1, double nb2, double na0, double na1, double na2);
        float process(float input);
        void reset() { z1 = z2 = 0.0; }
    };
    struct SpectrumFifo
    {
        static constexpr int capacity = 8192;
        juce::AbstractFifo fifo { capacity };
        std::array<float, capacity> data {};
        void write(float sample);
        int read(float* destination, int count);
    };

    static void makeBell(Biquad&, double, double, double, double);
    static void makeShelf(Biquad&, double, double, double, double, bool);
    void updateFilters();
    static float value(juce::AudioProcessorValueTreeState&, const juce::String&);

    double sampleRate_ = 44100.0;
    std::array<std::array<Biquad, 2>, 3> fixedFilters_ {};
    std::array<std::array<Biquad, 2>, extraBandCount> extraFilters_ {};
    std::array<float, 3> lastFixed_ { -999.0f, -999.0f, -999.0f };
    std::array<std::array<float, 3>, extraBandCount> lastExtra_ {};
    std::array<bool, extraBandCount> lastExtraActive_ {};
    SpectrumFifo spectrumFifo_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrunoEQAudioProcessor)
};

