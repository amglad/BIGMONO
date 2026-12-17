/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
BIGMONOAudioProcessor::BIGMONOAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

BIGMONOAudioProcessor::~BIGMONOAudioProcessor()
{
}

//==============================================================================
const juce::String BIGMONOAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool BIGMONOAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool BIGMONOAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool BIGMONOAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double BIGMONOAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int BIGMONOAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int BIGMONOAudioProcessor::getCurrentProgram()
{
    return 0;
}

void BIGMONOAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String BIGMONOAudioProcessor::getProgramName (int index)
{
    return {};
}

void BIGMONOAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void BIGMONOAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    monoAmount.reset (sampleRate, 0.02);
    scopeBuffer.setSampleRate (sampleRate);
    monoAmount.setCurrentAndTargetValue (monoParam->load() > 0.5f ? 1.f : 0.f);
}

void BIGMONOAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool BIGMONOAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void BIGMONOAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());
    
    monoAmount.setTargetValue (monoParam->load() > 0.5f ? 1.f : 0.f);
    
    // mono layouts, or stereo with nothing to do, pass straight through
    if (buffer.getNumChannels() < 2 || (! monoAmount.isSmoothing() && monoAmount.getTargetValue() == 0.f))
    {
        scopeBuffer.push (buffer);
        return;
    }
    
    auto* leftChannel = buffer.getWritePointer (0);
    auto* rightChannel = buffer.getWritePointer (1);
    int numSamples = buffer.getNumSamples();
    
    if (! monoAmount.isSmoothing())
    {
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float monoSample = (leftChannel[sample] + rightChannel[sample]) * 0.5f;
            leftChannel[sample] = monoSample;
            rightChannel[sample] = monoSample;
        }
    }
    else
    {
        // crossfade between stereo and mono while the switch ramps
        for (int sample = 0; sample < numSamples; ++sample)
        {
            float amount = monoAmount.getNextValue();
            float monoSample = (leftChannel[sample] + rightChannel[sample]) * 0.5f;
            leftChannel[sample] += amount * (monoSample - leftChannel[sample]);
            rightChannel[sample] += amount * (monoSample - rightChannel[sample]);
        }
    }
    
    scopeBuffer.push (buffer);
}

//==============================================================================
bool BIGMONOAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* BIGMONOAudioProcessor::createEditor()
{
    return new BIGMONOAudioProcessorEditor (*this);
}

//==============================================================================
void BIGMONOAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BIGMONOAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorValueTreeState::ParameterLayout BIGMONOAudioProcessor::createParameters() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;

    const int versionHint_0 = 1;
    const int versionHint_1 = 2;
    
    parameters.push_back (std::make_unique<juce::AudioParameterBool> (juce::ParameterID {"MONO", versionHint_0}, "Mono", false));
    
    // which button style is showing, room for up to 10
    parameters.push_back (std::make_unique<juce::AudioParameterInt> (juce::ParameterID {"STYLE", versionHint_1}, "Button Style", 0, 31, 0,
                                                                     juce::AudioParameterIntAttributes().withAutomatable (false)));

    return {parameters.begin(), parameters.end()};
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BIGMONOAudioProcessor();
}
