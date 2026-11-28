#pragma once
#include "PluginProcessor.h"

class BrunoEQAudioProcessorEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BrunoEQAudioProcessorEditor(BrunoEQAudioProcessor&);
    ~BrunoEQAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    juce::Rectangle<float> graphBounds() const;
    void drawGraph(juce::Graphics&, juce::Rectangle<float>);
    void setPointFromPosition(int, juce::Point<float>);
    int pointAt(juce::Point<float>) const;
    BrunoEQAudioProcessor& processor_;
    std::array<juce::Slider, 4> knobs_;
    std::array<juce::Label, 4> labels_;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 4> attachments_;
    juce::TextButton bypass_ { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment_;
    std::array<float, BrunoEQAudioProcessor::fftSize * 2> fftBuffer_ {};
    std::array<float, BrunoEQAudioProcessor::fftSize> fifoBuffer_ {};
    std::array<float, 1024> spectrum_ {};
    int fifoIndex_ = 0;
    juce::dsp::FFT fft_ { BrunoEQAudioProcessor::fftOrder };
    int dragPoint_ = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BrunoEQAudioProcessorEditor)
};

