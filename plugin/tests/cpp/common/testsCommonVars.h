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

#pragma once

namespace test
{
   constexpr double kSampleRate = 44100.0;
   constexpr float kTolerance = 1e-4f;
   constexpr float kMaxDelayTime = 3.0f;
   constexpr float kTestTimeSeconds = 4 * kMaxDelayTime;
}

enum delayType
{
    STRAIGHT,
    HALF_REVERSED,
    REVERSED
};

struct GoldenVectTestCase
{
    std::string inFile;
    std::string outFile;
    delayType delayType;
    float feedback;
    float delayTime;
    float dryWet;
};
