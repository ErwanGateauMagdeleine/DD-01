/* AW-01 - AutoWah JUCE based audio plugin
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

#include <catch2/catch_all.hpp>
#include "testsCommonVars.h"
#include "wavIo.h"
#include "PluginProcessor.h"
#include <algorithm>

TEST_CASE("Plugin compares with golden Vector", "[audio]")
{
    static constexpr int samplesPerBlock = 512;
    int numChannels = GENERATE(1, 2);

    AudioPluginAudioProcessor processor;
    auto data = GENERATE(values<GoldenVectTestCase>({
        {"/one-time-piano.wav", "/one-time-piano-processed-rev-dw-0-5.wav", delayType::REVERSED, 0.25f, 0.3f, 0.5f},
        {"/one-time-piano.wav", "/one-time-piano-processed-rev-dw-0-3.wav", delayType::STRAIGHT, 0.65f, 0.6f, 0.3f}
    }));

    const std::string dir = AUDIO_DIR;

    Audio expectedOut = loadWav(dir + data.outFile);
    Audio inSignal = loadWav(dir + data.inFile);

    REQUIRE(expectedOut.numChannels == inSignal.numChannels);
    REQUIRE(expectedOut.sampleRate == inSignal.sampleRate);
    REQUIRE(expectedOut.getNumFrames() >= inSignal.getNumFrames());

    juce::AudioBuffer<float> buffer(numChannels, samplesPerBlock);
    juce::MidiBuffer midi;

    auto * feedBack = processor.parameters.getParameter("Delay Feedback");
    auto * dryWet = processor.parameters.getParameter("Dry Wet");
    auto * time = processor.parameters.getParameter("Delay Time");
    auto * type = processor.parameters.getParameter("Delay Type");

    feedBack->setValueNotifyingHost(feedBack->convertTo0to1(data.feedback));
    dryWet->setValueNotifyingHost(dryWet->convertTo0to1(data.dryWet));
    time->setValueNotifyingHost(time->convertTo0to1(data.delayTime));
    type->setValueNotifyingHost(type->convertTo0to1(static_cast<float>(data.delayType)));

    processor.prepareToPlay(test::kSampleRate, samplesPerBlock);

    for(int startFrame = 0; startFrame <= expectedOut.getNumFrames(); startFrame += samplesPerBlock)
    {
        int framesToCompare = std::min(samplesPerBlock, static_cast<int>(expectedOut.getNumFrames()) - startFrame);

        buffer.clear();

        for (int chan = 0; chan < numChannels; chan++)
        {
            for (int sample = 0; sample < framesToCompare; ++sample)
            {
                const size_t frame = startFrame + sample;

                if (frame < inSignal.getNumFrames())
                {
                    buffer.setSample(chan, sample, inSignal.samples[frame]);
                }
            }
        }

        processor.processBlock(buffer, midi);

        for (int chan = 0; chan < numChannels; chan++)
        {
            for (int sample = 0; sample < framesToCompare; sample++)
            {
                const size_t frame = startFrame + sample;

                REQUIRE_THAT(buffer.getSample(chan, sample),
                             Catch::Matchers::WithinAbs(
                             expectedOut.samples[frame],
                             test::kTolerance));
            }
        }
    }
}
