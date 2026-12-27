/*
    What the editor (ui.wasm) and the engine (module.wasm) exchange beside parameters and whole states. Both sides hold a complete
    processor. The editor's never plays: it is what the editor edits and reads.

        file         both           a file of the user's folder (programs, themes and settings), see wclap_juce/file_sync.h
        filesDone    module -> UI   all of the user's files were sent
        status       module -> UI   a EngineStatus, then per smoothed parameter its modulation amount, value and modulated value
        scope        module -> UI   the scope's signals one after the other, int16 each
        scopeCleared module -> UI   the song has stopped
        caught       module -> UI   int32: the MIDI controller that was moved while the editor learns, + 128 on channel 2
        request      UI -> module   uint8: MoniqueAudioProcessor::ENGINE_REQUEST
        scopeOpen    UI -> module   uint8
        morphValues  UI -> module   a MorphValue for each saved parameter: while the values glide to a new morph source
        learning     UI -> module   uint8: repeated while the editor learns
*/

#pragma once

#include "scope.h"

#include <core/monique_core_Processor.h>
#include <core/monique_core_Synth.h>

#include <wclap_juce/file_sync.h>
#include <wclap_juce/protocol.h>

namespace monique_sync
{
enum Frame : uint8_t
{
    kFile = juce::webclap::protocol::firstPluginType,
    kFilesDone,
    kStatus,
    kScope,
    kScopeCleared,
    kCaught,
    kRequest,
    kScopeOpen,
    kMorphValues,
    kLearning
};

struct MorphValue
{
    float value, modulation;
};

struct EngineStatus
{
    float sampleRate = 0, bpm = 0;
    int32_t note = -1;
    float oscModulation[3] = {};
    float peak = 0;
    uint32_t keys[4] = {};
    MoniqueAudioProcessor::EngineState engine;
};
static_assert (std::is_trivially_copyable_v<EngineStatus>);

constexpr float scopeScale = 8192.0f; // room for 4 times full scale
constexpr int maxScopeSamples = 8192; // of one frame

/** The parameters whose state while playing the sliders show, in the same order on both sides. */
inline std::vector<ParameterRuntimeInfo*> getSmoothed (MoniqueAudioProcessor& processor)
{
    std::vector<ParameterRuntimeInfo*> infos;
    for (auto* parameter : processor.synth_data->get_all_parameters())
        if (auto& info = parameter->get_runtime_info(); info.my_smoother != nullptr)
            infos.push_back (&info);
    return infos;
}

inline juce::File getUserFolder() { return juce::File (GET_ROOT_FOLDER().getFullPathName() + PROJECT_FOLDER); }
} // namespace monique_sync
