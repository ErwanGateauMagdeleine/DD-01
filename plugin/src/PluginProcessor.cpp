/* DD-01 - Digital delay JUCE based audio plugin
   Copyright (C) 2026 Erwan Gateau-Magdeleine

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <https://www.gnu.org/licenses/>.
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"


//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       parameters(*this, nullptr, "parameters", createParameterLayout())
{
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    auto delayTime = parameters.getRawParameterValue("Delay Time")->load();
    smoothedDelayTime.setCurrentAndTargetValue(delayTime);

    auto delayFeedback = parameters.getRawParameterValue("Delay Feedback")->load();
    smoothedDelayFeedback.setCurrentAndTargetValue(delayFeedback);

    auto delayType = static_cast<delay<float>::delayType>(parameters.getRawParameterValue("Delay Type")->load());

    for (auto& delay : delays)
    {
        delay.prepare(sampleRate, kMaxDelayTimeInS);
        delay.setDelayTime(delayTime);
        delay.setFeedback(delayFeedback);
        delay.setDelayType(delayType);

    }
    auto dryWet = parameters.getRawParameterValue("Dry Wet")->load();
    smoothedDryWet.setCurrentAndTargetValue(dryWet);
}

void AudioPluginAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    /* Only mono and stereo are supported */
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    if (layouts.getMainInputChannels() != layouts.getMainOutputChannels())
        return false;

    return true;
  #endif
}

void AudioPluginAudioProcessor::updateDelaySmoothedParameters()
{
    if (smoothedDelayFeedback.isSmoothing())
    {
        auto feedback = smoothedDelayFeedback.getNextValue();
        for (auto& delay : delays)
        {
            delay.setFeedback(feedback);
        }
    }

    if (smoothedDelayTime.isSmoothing())
    {
        auto delayTime = smoothedDelayTime.getNextValue();
        for (auto& delay : delays)
        {
            delay.setDelayTime(delayTime);
        }
    }
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;

    /* Update parameters smoothed values target */
    smoothedDelayTime.setTargetValue(parameters.getRawParameterValue("Delay Time")->load());
    smoothedDelayFeedback.setTargetValue(parameters.getRawParameterValue("Delay Feedback")->load());
    smoothedDryWet.setTargetValue(parameters.getRawParameterValue("Dry Wet")->load());

    for (int i = 0; i < buffer.getNumSamples(); i++)
    {
        updateDelaySmoothedParameters();
        auto dryWet = smoothedDryWet.getNextValue();

        for (int chan = 0; chan < buffer.getNumChannels(); chan++)
        {
            auto inSample = buffer.getWritePointer(chan)[i];
            buffer.setSample(chan, i, (1 - dryWet) * inSample + dryWet * delays[static_cast<size_t>(chan)].process(inSample));
        }
    }
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ignoreUnused (destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    juce::ignoreUnused (data);
    juce::ignoreUnused (sizeInBytes);
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout AudioPluginAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::NormalisableRange<float> feedbackRange(0.0f, 1.0f);
    feedbackRange.setSkewForCentre(0.5f);

    layout.add(std::make_unique<juce::AudioParameterFloat>("Delay Time",
                                                           "Delay Time",
                                                           juce::NormalisableRange<float>(0.001f, kMaxDelayTimeInS),
                                                           0.5f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterFloat>("Delay Feedback",
                                                           "Delay Feedback",
                                                           feedbackRange,
                                                           0.0f
                                                          ));

    layout.add(std::make_unique<juce::AudioParameterChoice>("Delay Type",
                                                            "Delay Type",
                                                            juce::StringArray{"STR", "HALF-REV", "REV"},
                                                            0
                                                           ));

    layout.add(std::make_unique<juce::AudioParameterFloat>("Dry Wet",
                                                           "Dry Wet",
                                                           juce::NormalisableRange<float>(0.0f, 1.0f),
                                                           0.5f
                                                          ));

    return layout;
}

//==============================================================================

void AudioPluginAudioProcessor::parameterChanged(const juce::String& parameterID, float newValue)
{
    juce::ignoreUnused (parameterID);
    juce::ignoreUnused (newValue);
}
