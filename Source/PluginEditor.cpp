#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour bg { 0xff090b12 }, panel { 0xff101522 }, text { 0xffe6f0ff }, muted { 0xff8996aa };
const juce::Colour cyan { 0xff39f5df }, purple { 0xffbd65ff }, pink { 0xffff4fa3 }, lime { 0xffc9ff45 };
juce::String pointId(int i, const char* suffix) { return "point" + juce::String(i + 1) + suffix; }
}

BrunoEQAudioProcessorEditor::BrunoEQAudioProcessorEditor(BrunoEQAudioProcessor& p)
    : AudioProcessorEditor(&p), processor_(p)
{
    setSize(820, 560);
    const std::array<juce::String, 4> ids { "lowGain", "midGain", "highGain", "outputGain" };
    const std::array<juce::String, 4> names { "BASS", "MID", "TREBLE", "OUTPUT" };
    for (int i = 0; i < 4; ++i)
    {
        auto& slider = knobs_[(size_t)i];
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 20);
        slider.setColour(juce::Slider::rotarySliderFillColourId, i == 0 ? cyan : i == 1 ? purple : i == 2 ? pink : lime);
        slider.setColour(juce::Slider::thumbColourId, text);
        slider.setColour(juce::Slider::textBoxTextColourId, text);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, panel);
        addAndMakeVisible(slider);
        labels_[(size_t)i].setText(names[(size_t)i], juce::dontSendNotification);
        labels_[(size_t)i].setJustificationType(juce::Justification::centred);
        labels_[(size_t)i].setColour(juce::Label::textColourId, muted);
        addAndMakeVisible(labels_[(size_t)i]);
        attachments_[(size_t)i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor_.parameters, ids[(size_t)i], slider);
    }
    bypass_.setClickingTogglesState(true);
    bypass_.setColour(juce::TextButton::buttonColourId, panel);
    bypass_.setColour(juce::TextButton::buttonOnColourId, pink.withAlpha(0.35f));
    bypass_.setColour(juce::TextButton::textColourOffId, text);
    bypass_.setColour(juce::TextButton::textColourOnId, pink);
    addAndMakeVisible(bypass_);
    bypassAttachment_ = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor_.parameters, "bypass", bypass_);
    startTimerHz(30);
}

BrunoEQAudioProcessorEditor::~BrunoEQAudioProcessorEditor() { stopTimer(); }

juce::Rectangle<float> BrunoEQAudioProcessorEditor::graphBounds() const { return { 36.0f, 106.0f, (float)getWidth() - 72.0f, 280.0f }; }

void BrunoEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setColour(text); g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold))); g.drawText("BRUNO EQ", 36, 22, 220, 34, juce::Justification::centredLeft);
    g.setColour(muted); g.setFont(11.0f); g.drawText("3-BAND • LIVE SPECTRUM", 38, 58, 300, 18, juce::Justification::centredLeft);
    auto graph = graphBounds();
    g.setColour(panel); g.fillRoundedRectangle(graph, 12.0f);
    drawGraph(g, graph);
    const std::array<juce::Colour, 3> colors { cyan, purple, pink };
    const std::array<float, 3> gains { processor_.parameters.getRawParameterValue("lowGain")->load(), processor_.parameters.getRawParameterValue("midGain")->load(), processor_.parameters.getRawParameterValue("highGain")->load() };
    const std::array<float, 3> freqs { 120.0f, 1000.0f, 8000.0f };
    for (int b = 0; b < 3; ++b)
    {
        const auto x = graph.getX() + (std::log(freqs[(size_t)b] / 20.0f) / std::log(1000.0f)) * graph.getWidth();
        const auto y = graph.getCentreY() - gains[(size_t)b] * (graph.getHeight() / 28.0f);
        g.setColour(colors[(size_t)b]); g.fillEllipse(x - 6, y - 6, 12, 12);
    }
    for (int i = 0; i < BrunoEQAudioProcessor::extraBandCount; ++i)
    {
        if (processor_.parameters.getRawParameterValue(pointId(i, "Active"))->load() < 0.5f) continue;
        const auto f = processor_.parameters.getRawParameterValue(pointId(i, "Freq"))->load();
        const auto db = processor_.parameters.getRawParameterValue(pointId(i, "Gain"))->load();
        const auto x = graph.getX() + (std::log(f / 20.0f) / std::log(1000.0f)) * graph.getWidth();
        const auto y = graph.getCentreY() - db * (graph.getHeight() / 28.0f);
        g.setColour(lime); g.drawEllipse(x - 7, y - 7, 14, 14, 2.0f);
    }
    g.setColour(muted); g.setFont(11.0f); g.drawText("CLICK TO ADD A PEAK  •  DRAG TO SHAPE  •  UP TO 6 EXTRA POINTS", 38, 395, getWidth() - 76, 18, juce::Justification::centredLeft);
}

void BrunoEQAudioProcessorEditor::drawGraph(juce::Graphics& g, juce::Rectangle<float> area)
{
    g.saveState(); g.reduceClipRegion(area.toNearestInt());
    for (int i = 0; i <= 10; ++i)
    {
        const auto x = area.getX() + area.getWidth() * i / 10.0f;
        g.setColour(juce::Colour(0xff263244)); g.drawVerticalLine((int)x, area.getY(), area.getBottom());
    }
    for (int i = 0; i <= 4; ++i)
    {
        const auto y = area.getY() + area.getHeight() * i / 4.0f;
        g.setColour(juce::Colour(0xff263244)); g.drawHorizontalLine((int)y, area.getX(), area.getRight());
    }
    for (int i = 0; i < 5; ++i)
    {
        const auto x = area.getX() + area.getWidth() * i / 4.0f;
        const auto hz = 20.0 * std::pow(1000.0, i / 4.0);
        g.setColour(muted); g.setFont(10.0f); g.drawText(juce::String((int)hz) + " Hz", (int)x - 24, (int)area.getBottom() - 18, 52, 14, juce::Justification::centred);
    }
    drawSpectrum(g, area);
    // A visual approximation of the combined EQ response, independent of the live spectrum.
    juce::Path response;
    for (int i = 0; i <= 256; ++i)
    {
        const auto x = area.getX() + area.getWidth() * i / 256.0f;
        const auto f = 20.0 * std::pow(1000.0, i / 256.0);
        const auto bass = processor_.parameters.getRawParameterValue("lowGain")->load();
        const auto mid = processor_.parameters.getRawParameterValue("midGain")->load();
        const auto treble = processor_.parameters.getRawParameterValue("highGain")->load();
        auto db = bass / (1.0 + std::pow(f / 120.0, 2.0));
        db += mid * std::exp(-0.5 * std::pow(std::log(f / 1000.0) / 0.55, 2.0));
        db += treble / (1.0 + std::pow(8000.0 / f, 2.0));
        for (int band = 0; band < BrunoEQAudioProcessor::extraBandCount; ++band)
        {
            if (processor_.parameters.getRawParameterValue(pointId(band, "Active"))->load() < 0.5f) continue;
            const auto center = processor_.parameters.getRawParameterValue(pointId(band, "Freq"))->load();
            const auto gain = processor_.parameters.getRawParameterValue(pointId(band, "Gain"))->load();
            const auto q = processor_.parameters.getRawParameterValue(pointId(band, "Q"))->load();
            db += gain * std::exp(-0.5 * std::pow(std::log(f / center) * q, 2.0));
        }
        const auto y = area.getCentreY() - (float) db * (area.getHeight() / 28.0f);
        if (i == 0) response.startNewSubPath(x, y); else response.lineTo(x, y);
    }
    g.setColour(lime.withAlpha(0.75f)); g.strokePath(response, juce::PathStrokeType(2.0f));
    g.restoreState();
}

void BrunoEQAudioProcessorEditor::drawSpectrum(juce::Graphics& g, juce::Rectangle<float> area)
{
    if (!spectrumReady_) return;

    constexpr float analyzerFloorDb = -100.0f;
    constexpr float analyzerCeilingDb = -24.0f;
    juce::Path fill;
    juce::Path trace;
    fill.startNewSubPath(area.getX(), area.getBottom());

    const auto sampleRate = juce::jmax(1.0, processor_.getCurrentSampleRate());
    for (int i = 0; i < 512; ++i)
    {
        const auto x = area.getX() + area.getWidth() * (float) i / 511.0f;
        const auto frequency = 20.0 * std::pow(1000.0, (double) i / 511.0);
        const auto bin = juce::jlimit(1, fftSize / 2 - 1,
                                      (int) std::round(frequency * fftSize / sampleRate));
        const auto db = juce::jlimit(analyzerFloorDb, analyzerCeilingDb, spectrumDb_[(size_t) bin]);
        const auto normalized = (db - analyzerFloorDb) / (analyzerCeilingDb - analyzerFloorDb);
        const auto y = area.getBottom() - normalized * area.getHeight();
        if (i == 0)
        {
            fill.lineTo(x, y);
            trace.startNewSubPath(x, y);
        }
        else
        {
            fill.lineTo(x, y);
            trace.lineTo(x, y);
        }
    }
    fill.lineTo(area.getRight(), area.getBottom());
    fill.closeSubPath();
    g.setColour(juce::Colour(0xff8490a2).withAlpha(0.20f));
    g.fillPath(fill);
    g.setColour(juce::Colour(0xffb3bdca).withAlpha(0.85f));
    g.strokePath(trace, juce::PathStrokeType(1.25f));
}

void BrunoEQAudioProcessorEditor::updateSpectrum()
{
    constexpr auto windowScale = 1.0 / (double) (fftSize * 0.25);
    for (int i = 0; i < fftSize; ++i)
    {
        const auto historyIndex = (historyWriteIndex_ + i) % fftSize;
        const auto window = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * i / (fftSize - 1));
        fftBuffer_[(size_t) i] = audioHistory_[(size_t) historyIndex] * (float) window;
    }

    fft_.performFrequencyOnlyForwardTransform(fftBuffer_.data());
    for (int bin = 1; bin < fftSize / 2; ++bin)
    {
        const auto magnitude = (float) (fftBuffer_[(size_t) bin] * windowScale);
        const auto db = juce::Decibels::gainToDecibels(magnitude, -120.0f);
        auto& displayedDb = spectrumDb_[(size_t) bin];
        if (!spectrumReady_)
            displayedDb = db;
        else
            displayedDb += (db - displayedDb) * (db > displayedDb ? 0.55f : 0.18f);
    }
    spectrumReady_ = true;
}

void BrunoEQAudioProcessorEditor::resized()
{
    const auto width = getWidth();
    const auto start = 64, slot = (width - 128) / 4;
    for (int i = 0; i < 4; ++i)
    {
        const auto x = start + i * slot;
        labels_[(size_t)i].setBounds(x, 435, slot, 22);
        knobs_[(size_t)i].setBounds(x + 20, 456, slot - 40, 88);
    }
    bypass_.setBounds(width - 132, 28, 96, 34);
}

int BrunoEQAudioProcessorEditor::pointAt(juce::Point<float> pos) const
{
    const auto graph = graphBounds();
    for (int i = 0; i < BrunoEQAudioProcessor::extraBandCount; ++i)
    {
        if (processor_.parameters.getRawParameterValue(pointId(i, "Active"))->load() < 0.5f) continue;
        const auto f = processor_.parameters.getRawParameterValue(pointId(i, "Freq"))->load();
        const auto db = processor_.parameters.getRawParameterValue(pointId(i, "Gain"))->load();
        const auto x = graph.getX() + std::log(f / 20.0f) / std::log(1000.0f) * graph.getWidth();
        const auto y = graph.getCentreY() - db * graph.getHeight() / 28.0f;
        if (pos.getDistanceFrom({ x, y }) < 18.0f) return i;
    }
    return -1;
}

void BrunoEQAudioProcessorEditor::setPointFromPosition(int index, juce::Point<float> pos)
{
    auto graph = graphBounds();
    const auto x = juce::jlimit(graph.getX(), graph.getRight(), pos.x);
    const auto y = juce::jlimit(graph.getY(), graph.getBottom(), pos.y);
    auto frequency = 20.0f * std::pow(1000.0f, (x - graph.getX()) / graph.getWidth());
    auto gain = (graph.getCentreY() - y) * 28.0f / graph.getHeight();
    auto setValue = [this](const juce::String& id, float v)
    {
        if (auto* p = processor_.parameters.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    setValue(pointId(index, "Freq"), frequency);
    setValue(pointId(index, "Gain"), gain);
    setValue(pointId(index, "Active"), 1.0f);
    repaint();
}

void BrunoEQAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (!graphBounds().contains(e.position)) return;
    dragPoint_ = pointAt(e.position);
    if (dragPoint_ < 0)
    {
        for (int i = 0; i < BrunoEQAudioProcessor::extraBandCount; ++i)
            if (processor_.parameters.getRawParameterValue(pointId(i, "Active"))->load() < 0.5f) { dragPoint_ = i; break; }
        if (dragPoint_ >= 0) setPointFromPosition(dragPoint_, e.position);
    }
}

void BrunoEQAudioProcessorEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (dragPoint_ >= 0) setPointFromPosition(dragPoint_, e.position);
}

void BrunoEQAudioProcessorEditor::timerCallback()
{
    float samples[4096];
    const auto count = processor_.pullAudioSamples(samples, 4096);
    for (int i = 0; i < count; ++i)
    {
        audioHistory_[(size_t) historyWriteIndex_] = samples[i];
        historyWriteIndex_ = (historyWriteIndex_ + 1) % fftSize;
        historySamples_ = juce::jmin(fftSize, historySamples_ + 1);
        ++samplesSinceAnalysis_;
    }

    if (historySamples_ == fftSize && samplesSinceAnalysis_ >= 1024)
    {
        updateSpectrum();
        samplesSinceAnalysis_ = 0;
    }
    repaint(graphBounds().toNearestInt());
}
