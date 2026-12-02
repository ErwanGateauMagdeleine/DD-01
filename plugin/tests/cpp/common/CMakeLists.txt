# DD-01 - Digital delay JUCE based audio plugin
# Copyright (C) 2026 Erwan Gateau-Magdeleine
#
#  This program is free software: you can redistribute it and/or modify
#  it under the terms of the GNU General Public License as published by
#  the Free Software Foundation, either version 3 of the License, or
#  (at your option) any later version.
#
#  This program is distributed in the hope that it will be useful,
#  but WITHOUT ANY WARRANTY; without even the implied warranty of
#  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
#  GNU General Public License for more details.
#
#  You should have received a copy of the GNU General Public License
#  along with this program. If not, see <https://www.gnu.org/licenses/>.

add_subdirectory(Catch2)
add_subdirectory(dr_libs)

add_library(test_common STATIC
    wavIo.cpp
)

target_include_directories(test_common
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(test_common PUBLIC AUDIO_DIR="${CMAKE_CURRENT_SOURCE_DIR}/audio")

target_link_libraries(test_common PUBLIC Catch2::Catch2)
target_include_directories(test_common SYSTEM PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/dr_libs)
