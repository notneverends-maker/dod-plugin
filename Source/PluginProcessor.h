#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DodDSP.h"

class DodProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    DodProcessor();
    ~DodProcessor() override { stopTimer(); }

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    /** Laddar en egen IR-fil (WAV/AIFF) och väljer "Egen IR". */
    void loadUserIR (const juce::File& file);
    juce::File getUserIRFile() const { return userIRFile; }
    /** Laddar rätt impulssvar om kabinettvalet ändrats. Meddelandetråden. */
    void syncCabinet();

private:
    dod::Params readParams() const;

    dod::Engine engine;
    void timerCallback() override;

    int currentProgram = 0;
    int loadedCabinet = -1;
    juce::File userIRFile;
    juce::String loadedUserPath;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DodProcessor)
};
