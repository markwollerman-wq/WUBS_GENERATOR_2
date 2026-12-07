#include "PluginProcessor.h"
#include "PluginEditor.h"

DubstepMIDIProcessor::DubstepMIDIProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void DubstepMIDIProcessor::prepareToPlay (double, int) {}

bool DubstepMIDIProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    return mainOut == juce::AudioChannelSet::stereo()
        || mainOut == juce::AudioChannelSet::mono();
}

void DubstepMIDIProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    buffer.clear();

    if (auto* ph = getPlayHead())
    {
        auto pos = ph->getPosition();
        if (pos.hasValue())
        {
            auto bpmOpt = pos->getBpm();
            if (bpmOpt.hasValue())
                hostBpm = *bpmOpt;
        }
    }
}

void DubstepMIDIProcessor::generate()
{
    result = engine.generate (rootNote, scale, intensity, diversity, hostBpm);
    woller::applyChopMode (result, chopMode);
    generated = true;
}

void DubstepMIDIProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("DubstepMIDI");
    state.setProperty ("rootNote",  rootNote,                             nullptr);
    state.setProperty ("scale",     (int) scale,                          nullptr);
    state.setProperty ("intensity", (int) intensity,                      nullptr);
    state.setProperty ("chopMode",  (int) chopMode,                       nullptr);
    state.setProperty ("diversity", (int) diversity,                      nullptr);

    juce::MemoryOutputStream out (destData, false);
    state.writeToStream (out);
}

void DubstepMIDIProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto state = juce::ValueTree::readFromData (data, (size_t) sizeInBytes);
    if (state.isValid())
    {
        rootNote  = (int)                    state.getProperty ("rootNote",  5);
        scale     = (woller::Scale)     (int) state.getProperty ("scale",     0);
        intensity = (woller::Intensity) (int) state.getProperty ("intensity", 1);
        chopMode  = (woller::ChopMode)  (int) state.getProperty ("chopMode",  0);
        diversity = (woller::Diversity) (int) state.getProperty ("diversity", 1);
    }
}

juce::AudioProcessorEditor* DubstepMIDIProcessor::createEditor()
{
    return new DubstepMIDIEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DubstepMIDIProcessor();
}
