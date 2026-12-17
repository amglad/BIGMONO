/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "ScopeBuffer.h"

//==============================================================================
/**
*/
class BIGMONOAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    BIGMONOAudioProcessor();
    ~BIGMONOAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    
    // get apvts
    juce::AudioProcessorValueTreeState& getApvts() noexcept { return apvts; }
    
    // the output as it leaves the plugin, for the oscilloscope style to draw
    const ScopeBuffer& getScopeBuffer() const noexcept { return scopeBuffer; }


private:
    
    /* APVTS */
    juce::AudioProcessorValueTreeState::ParameterLayout createParameters();
    juce::AudioProcessorValueTreeState apvts {*this, nullptr, "Parameters", createParameters()};
    std::atomic<float>* monoParam = apvts.getRawParameterValue ("MONO");
    
    /* ramps between stereo and mono so toggling doesn't click */
    juce::SmoothedValue<float> monoAmount;
    
    /* last few thousand output samples, read by the UI */
    ScopeBuffer scopeBuffer;
    
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BIGMONOAudioProcessor)
};
