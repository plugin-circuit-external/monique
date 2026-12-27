// Monique as module.wasm: the original's processor without its editor (MONIQUE_HEADLESS), wrapped by circuit-forge's plugin.cpp.
// SynthPage is the module's end of sync.h.

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include "sync.h"
#include "ui/monique_ui_AmpPainter.h"
#include "ui/monique_ui_SegmentedMeter.h"

// The processor has one, but never makes it here
Monique_Ui_Refresher::~Monique_Ui_Refresher() noexcept {}
void Monique_Ui_Refresher::timerCallback() {}

using namespace monique_sync;

namespace
{
struct SynthPage final : wclap_juce::PageExtension
{
    void opened() override
    {
        lastStatus.clear();
        painter.setOpen (false);
        files.forget();
        sendingFiles = true;
    }

    void receive (juce::AudioProcessor& p, uint8_t type, const void* payload, size_t size) override
    {
        auto& processor = static_cast<MoniqueAudioProcessor&> (p);
        const auto value = size == 1 ? *static_cast<const uint8_t*> (payload) : uint8_t (0);

        switch (type)
        {
            case kFile: files.receive (payload, size); break;
            case kRequest:
                if (value == MoniqueAudioProcessor::PROGRAM_LOADS)
                    processor.wants_program_release = true;
                else if (value == MoniqueAudioProcessor::CLEAR_RECORD_BUFFER)
                    processor.wants_record_clear = true;
                else if (value == MoniqueAudioProcessor::RESET_NOTES)
                    processor.wants_note_reset = true;
                break;
            case kScopeOpen:
                processor.amp_painter = &painter;
                painter.setOpen (value != 0);
                break;
            case kMorphValues:
                for (size_t i = 0; i < size / sizeof (MorphValue); ++i)
                {
                    MorphValue morph;
                    std::memcpy (&morph, static_cast<const uint8_t*> (payload) + i * sizeof (morph), sizeof (morph));
                    auto& parameters = processor.synth_data->get_saveable_parameters();
                    if (i >= (size_t) parameters.size() || ! std::isfinite (morph.value) || ! std::isfinite (morph.modulation))
                        break;
                    auto* parameter = parameters.getUnchecked ((int) i);
                    parameter->set_value_without_notification (morph.value);
                    if (has_modulation (parameter))
                        parameter->set_modulation_amount_without_notification (morph.modulation);
                }
                break;
            case kLearning:
                // Ends by itself if the page goes away
                processor.midi_control_handler->samples_to_catch = value != 0 ? (int) processor.getSampleRate() : 0;
                break;
            default: break;
        }
    }

    void update (juce::AudioProcessor& p, const Sender& send) override
    {
        auto& processor = static_cast<MoniqueAudioProcessor&> (p);
        processor.peak_meter = &meter;

        if (sendingFiles && files.sendChanges ([&] (const std::vector<uint8_t>& payload) { send (kFile, payload.data(), payload.size()); }, 1 << 20))
        {
            sendingFiles = false;
            send (kFilesDone, nullptr, 0);
        }

        if (const auto caught = (int32_t) processor.midi_control_handler->caught_controller.exchange (-1); caught >= 0)
            send (kCaught, &caught, sizeof (caught));

        sendStatus (processor, send);

        if (painter.wasCleared() && painter.is_open())
            send (kScopeCleared, nullptr, 0);

        while (painter.is_open() && painter.getNumReady() > 0)
        {
            const auto numSamples = std::min (painter.getNumReady(), maxScopeSamples);
            scope.resize ((size_t) numSamples * numSignals);
            painter.read (numSamples, scope.data());
            scopeFrame.resize (scope.size());
            for (size_t i = 0; i < scope.size(); ++i)
                scopeFrame[i] = (int16_t) std::lround (juce::jlimit (-32767.0f, 32767.0f, std::isfinite (scope[i]) ? scope[i] * scopeScale : 0.0f));
            send (kScope, scopeFrame.data(), scopeFrame.size() * sizeof (int16_t));
        }
    }

    bool needsMainThread (juce::AudioProcessor& p) const noexcept override
    {
        return static_cast<MoniqueAudioProcessor&> (p).silent_changes != toldChanges;
    }

    /** The host asks for all values when the morphing has come to rest. */
    void runMainThread (juce::AudioProcessor& p) override
    {
        const auto changes = static_cast<MoniqueAudioProcessor&> (p).silent_changes.load();
        const auto now = juce::Time::getMillisecondCounter();
        if (std::exchange (seenChanges, changes) != changes)
            lastChange = now;
        else if (changes != toldChanges && now - lastChange > 200)
        {
            toldChanges = changes;
            p.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withParameterInfoChanged (true));
        }
    }

private:
    void sendStatus (MoniqueAudioProcessor& processor, const Sender& send)
    {
        if (smoothed.empty())
            smoothed = getSmoothed (processor);

        auto& voice = *processor.voice;
        EngineStatus status;
        status.sampleRate = (float) processor.getSampleRate();
        status.bpm = (float) processor.info->bpm;
        status.note = voice.get_current_note();
        status.peak = meter.take();
        for (int i = 0; i < 3; ++i)
        {
            status.oscModulation[i] = processor.synth_data->osc_datas[i]->last_modulation_value;
            status.engine.filter_env_amps[i] = voice.get_filter_env_amp (i);
            status.engine.lfo_amps[i] = voice.get_lfo_amp (i);
        }
        for (int i = 0; i < 4; ++i)
        {
            status.engine.mfo_amps[i] = voice.get_mfo_amp (i);
            status.keys[i] = processor.synth->get_note_down_store().held_keys[i];
        }
        status.engine.step = voice.get_current_arp_step();
        status.engine.step_amp = voice.get_arp_sequence_amp (status.engine.step);

        std::vector<uint8_t> frame (sizeof (status) + smoothed.size() * 3 * sizeof (float));
        std::memcpy (frame.data(), &status, sizeof (status));
        auto* values = frame.data() + sizeof (status);
        for (const auto* info : smoothed)
        {
            const float three[] { info->get_last_modulation_amount(), info->get_last_value_state(), info->get_last_modulation_state() };
            std::memcpy (values, three, sizeof (three));
            values += sizeof (three);
        }

        if (frame != lastStatus)
        {
            send (kStatus, frame.data(), frame.size());
            lastStatus = std::move (frame);
        }
    }

    bool sendingFiles = false;
    int seenChanges = 0, toldChanges = 0;
    juce::uint32 lastChange = 0;
    Monique_Ui_AmpPainter painter;
    Monique_Ui_SegmentedMeter meter;
    std::vector<ParameterRuntimeInfo*> smoothed;
    std::vector<uint8_t> lastStatus;
    std::vector<float> scope;
    std::vector<int16_t> scopeFrame;
    wclap_juce::FileSync files { getUserFolder() };
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<SynthPage>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, CLAP_PLUGIN_FEATURE_SYNTHESIZER, "mono synth", "basses", "leads", nullptr };

    static const PluginInfo info {
        "org.surge-synth-team.monique-monosynth",
        "Monique",
        "Surge Synth Team",
        "https://surge-synth-team.org/",
        JucePlugin_VersionString,
        "Monophonic synthesizer with three oscillators, three filters, morphing, a step sequencer and effects",
        features,
        "/ui/index.html",
        1025,
        847
    };

    return info;
}
