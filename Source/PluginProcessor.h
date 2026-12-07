#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "DubstepRelayEngine.h"

class DubstepMIDIProcessor : public juce::AudioProcessor
{
public:
    DubstepMIDIProcessor();
    ~DubstepMIDIProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Dubstep MIDI Generator"; }
    bool acceptsMidi()  const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ── Public API for the editor ─────────────────────────────
    void generate();

    int getRootNote()   const { return rootNote; }
    void setRootNote (int v)  { rootNote = std::clamp (v, 0, 11); }

    woller::Scale getScale()      const { return scale; }
    void setScale (woller::Scale s)     { scale = s; }

    woller::Intensity getIntensity()         const { return intensity; }
    void setIntensity (woller::Intensity i)        { intensity = i; }

    woller::ChopMode getChopMode()         const { return chopMode; }
    void setChopMode (woller::ChopMode m)        { chopMode = m; }

    woller::Diversity getDiversity()         const { return diversity; }
    void setDiversity (woller::Diversity d)        { diversity = d; }

    bool hasResult()     const { return generated; }
    const woller::GeneratedResult& getResult() const { return result; }

    double getHostBpm() const { return hostBpm; }

private:
    int rootNote = 5;  // F
    woller::Scale     scale     = woller::Scale::Minor;
    woller::Intensity intensity = woller::Intensity::Medium;
    woller::ChopMode  chopMode  = woller::ChopMode::Off;
    woller::Diversity diversity = woller::Diversity::Medium;
    double hostBpm = 140.0;
    bool   generated = false;

    woller::DubstepRelayEngine engine;
    woller::GeneratedResult    result;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DubstepMIDIProcessor)
};
