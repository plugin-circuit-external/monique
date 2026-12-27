/*
    Monique's editor as ui.wasm.

    The original editor runs on the original's processor, which never processes audio here. The kit's bridge carries the
    parameters and states, sync.h what the running engine shows, what the editor asks it for, and the user's files.

    The exports at the end are called from webclap-ui.js.
*/

#include <emscripten.h>

#include <wclap_juce/editor.h>
#include <wclap_juce/editor_bridge.h>

#include "WebFonts.h"
#include "sync.h"
#include "ui/monique_ui_AmpPainter.h"
#include "ui/monique_ui_LookAndFeel.h"
#include "ui/monique_ui_MainWindow.h"
#include "ui/monique_ui_Refresher.h"
#include "ui/monique_ui_SegmentedMeter.h"

using namespace monique_sync;

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

EM_JS (void, wclap_js_send, (const void* data, int size), {
    const host = Module["webclapHost"];
    if (host && host.send) host.send (HEAPU8.slice (data, data + size));
});

namespace
{
void sendToHost (const void* data, size_t size) { wclap_js_send (data, (int) size); }

struct App : private juce::MidiKeyboardState::Listener
{
    App()
    {
        prepare (48000.0);
        data.save_settings(); // the defaults, which are not the user's
        files.setShipped();
        smoothed = getSmoothed (processor);
        saved = getSaved();

        processor.tell_engine = [this] (MoniqueAudioProcessor::ENGINE_REQUEST request) { send (kRequest, (uint8_t) request); };
        static_cast<juce::MidiKeyboardState&> (processor).addListener (this);
        bridge.onPluginFrame = [this] (juce::uint8 type, const juce::uint8* payload, size_t size) { receiveFrame (type, payload, size); };
        bridge.onRemoteState = [this]
        {
            saved = getSaved();
            processor.is_state_to_send = false;
            recogniseProgram();
        };
        bridge.sendHello();
    }

    void createEditor()
    {
        editor.reset (base.createEditorIfNeeded());
        editor->setTopLeftPosition (0, 0);
        lastWidth = editor->getWidth();
        lastHeight = editor->getHeight();
        juce::webclap::setDesktop (lastWidth, lastHeight, pixelRatio);

        editor->addToDesktop (0);
        editor->setVisible (true);
        bridge.sendResize (lastWidth, lastHeight);
    }

    void tick (double timeMs)
    {
        if (startTime < 0)
            startTime = timeMs;

        // Without an answer from the module after a second, it shows the defaults
        if (editor == nullptr && ((bridge.getSnapshotsReceived() > 0 && hasUserFiles) || timeMs - startTime > 1000.0))
            createEditor();

        if (editor != nullptr && (editor->getWidth() != lastWidth || editor->getHeight() != lastHeight))
        {
            lastWidth = editor->getWidth();
            lastHeight = editor->getHeight();
            bridge.sendResize (lastWidth, lastHeight);
        }

        // What is here before that are defaults, which must not replace the engine's settings
        if (bridge.getSnapshotsReceived() == 0)
            return;

        sendMorph();
        sendScopeOpen();
        sendLearning (timeMs);

        // What is saved beside the parameters
        if (auto now = getSaved(); now != saved)
        {
            saved = std::move (now);
            processor.is_state_to_send = true;
        }
        if (std::exchange (processor.is_state_to_send, false))
            base.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));

        bridge.flush();

        // The module morphs by itself, a state has everything
        if (const auto changes = processor.silent_changes.load(); std::exchange (knownChanges, changes) != changes)
            bridge.assumeRemoteHasCurrentValues();

        if (hasUserFiles && timeMs - lastSettings > 250.0)
        {
            lastSettings = timeMs;
            data.save_settings();
        }
        if (hasUserFiles && timeMs - lastFiles > 100.0)
        {
            lastFiles = timeMs;
            files.sendChanges ([this] (const std::vector<uint8_t>& payload) { bridge.sendPluginFrame (kFile, payload.data(), payload.size()); }, 4 << 20);
        }
    }

    juce::ScopedJuceInitialiser_GUI juce;
    juce::AudioProcessor& base { *createPluginFilter() }; // lives as long as the page
    MoniqueAudioProcessor& processor { static_cast<MoniqueAudioProcessor&> (base) };
    MoniqueSynthData& data { *processor.synth_data };
    juce::webclap::ProcessorBridge bridge { base, sendToHost };
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    double pixelRatio = 1.0;

private:
    void recogniseProgram()
    {
        data.recognise_program();
        if (auto* window = dynamic_cast<Monique_Ui_Mainwindow*> (editor.get()))
            window->triggerAsyncUpdate();
    }

    void send (uint8_t type, uint8_t value) { bridge.sendPluginFrame (type, &value, 1); }

    /** The curves of envelopes and LFOs are drawn with the engine's sample rate. */
    void prepare (double rate)
    {
        base.setRateAndBufferSizeDetails (rate, 512);
        base.prepareToPlay (rate, 512);
    }

    std::vector<int> getSaved() const
    {
        return { data.is_stereo.get_value() > 0, data.keep_arp_always_on.get_value() > 0, data.keep_arp_always_off.get_value() > 0,
                 processor.midi_control_handler->revision };
    }

    void sendMorph()
    {
        const auto gliding = data.is_gliding();
        if (gliding)
        {
            std::vector<MorphValue> values;
            for (auto* parameter : data.get_saveable_parameters())
                values.push_back ({ parameter->get_value(), parameter->get_modulation_amount() });
            bridge.sendPluginFrame (kMorphValues, values.data(), values.size() * sizeof (MorphValue));
        }
        if (std::exchange (wasGliding, gliding) && ! gliding)
            processor.is_state_to_send = true; // with the new sources
    }

    void sendScopeOpen()
    {
        const auto open = processor.amp_painter != nullptr;
        if (std::exchange (scopeOpen, open) != open)
            send (kScopeOpen, open);
    }

    void sendLearning (double timeMs)
    {
        const auto learning = processor.midi_control_handler->is_learning() != nullptr;
        if (learning != wasLearning || (learning && timeMs - lastLearning > 300.0))
        {
            wasLearning = learning;
            lastLearning = timeMs;
            send (kLearning, learning);
        }
    }

    //==============================================================================
    void receiveFrame (juce::uint8 type, const juce::uint8* payload, size_t size)
    {
        switch (type)
        {
            case kStatus: receiveStatus (payload, size); break;
            case kScope: receiveScope (payload, size); break;
            case kScopeCleared:
                if (processor.amp_painter != nullptr)
                    processor.amp_painter->clear_and_keep_minimum();
                break;

            case kCaught:
                if (size == sizeof (int32_t))
                {
                    int32_t controller;
                    std::memcpy (&controller, payload, sizeof (controller));
                    processor.synth->learn_controller (controller);
                }
                break;

            case kFile: files.receive (payload, size); break;

            case kFilesDone:
                hasUserFiles = true;
                data.load_settings();
                MoniqueSynthData::refresh_banks_and_programms (data);
                recogniseProgram();
                break;

            default: break;
        }
    }

    void receiveStatus (const juce::uint8* payload, size_t size)
    {
        if (size != sizeof (EngineStatus) + smoothed.size() * 3 * sizeof (float))
            return;

        EngineStatus status;
        std::memcpy (&status, payload, sizeof (status));
        payload += sizeof (status);
        for (auto* info : smoothed)
        {
            float three[3];
            std::memcpy (three, payload, sizeof (three));
            payload += sizeof (three);
            info->set_last_modulation_amount (three[0]);
            info->set_last_value_state (three[1]);
            info->set_last_modulation_state (three[2]);
        }

        if (status.sampleRate > 0 && ! juce::exactlyEqual ((double) status.sampleRate, base.getSampleRate()))
            prepare (status.sampleRate);

        processor.engine_state = status.engine;
        processor.info->bpm = status.bpm;
        processor.voice->show_current_note (status.note);
        for (int i = 0; i < 3; ++i)
            data.osc_datas[i]->last_modulation_value = status.oscModulation[i];

        if (processor.peak_meter != nullptr)
        {
            const std::vector<float> level (2048, status.peak); // the length the meter looks at
            processor.peak_meter->process (level.data(), (int) level.size());
        }

        // The engine's notes on the keyboard. Not those that the user holds there: they end with the mouse
        const juce::ScopedValueSetter<bool> scope (receiving, true);
        for (int note = 0; note < 128; ++note)
        {
            const auto down = (status.keys[note / 32] & (1u << (note % 32))) != 0;
            auto& isShown = shown[(size_t) note];
            if (down && ! isShown && ! processor.isNoteOn (1, note))
            {
                processor.noteOn (1, note, 1.0f);
                isShown = true;
            }
            else if (! down && isShown)
            {
                processor.noteOff (1, note, 0.0f);
                isShown = false;
            }
        }
    }

    void receiveScope (const juce::uint8* payload, size_t size)
    {
        auto* painter = processor.amp_painter;
        const auto n = (int) (size / sizeof (int16_t) / numSignals);
        if (painter == nullptr || n == 0)
            return;

        std::vector<float> samples ((size_t) n * numSignals);
        for (size_t i = 0; i < samples.size(); ++i)
        {
            int16_t value;
            std::memcpy (&value, payload + i * sizeof (value), sizeof (value));
            samples[i] = (float) value / scopeScale;
        }
        const auto signal = [&] (int index) { return samples.data() + (size_t) index * (size_t) n; };

        painter->calc_new_cycle();
        for (int i = 0; i < 3; ++i)
        {
            painter->add_filter_env (i, signal (filterEnv1 + i), n);
            painter->add_filter (i, signal (filter1Left + i), signal (filter1Right + i), n);
        }
        painter->add_eq (signal (eq), n);
        painter->add_out (signal (outLeft), signal (outRight), n);
        painter->add_out_env (signal (outEnv), n);
        painter->add_master_osc (signal (masterOsc), signal (masterSwitch), n);
        painter->add_osc (1, signal (osc2), n);
        painter->add_osc (2, signal (osc3), n);
    }

    //==============================================================================
    void handleNoteOn (juce::MidiKeyboardState*, int channel, int note, float velocity) override
    {
        if (! receiving)
            bridge.sendMidi (juce::MidiMessage::noteOn (channel, note, velocity));
    }

    void handleNoteOff (juce::MidiKeyboardState*, int channel, int note, float velocity) override
    {
        if (! receiving)
            bridge.sendMidi (juce::MidiMessage::noteOff (channel, note, velocity));
    }

    wclap_juce::FileSync files { getUserFolder() };
    std::vector<ParameterRuntimeInfo*> smoothed;
    std::vector<int> saved;
    std::array<bool, 128> shown {};
    int lastWidth = 0, lastHeight = 0, knownChanges = 0;
    double startTime = -1.0, lastFiles = 0.0, lastSettings = 0.0, lastLearning = 0.0;
    bool hasUserFiles = false, receiving = false, wasGliding = false, scopeOpen = false, wasLearning = false;
};

App* app = nullptr;
} // namespace

extern "C"
{
EMSCRIPTEN_KEEPALIVE void wclap_ui_set_screen (int width, int height)
{
    juce::webclap::setScreenSize (width, height);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_init (double pixelRatio)
{
    if (app != nullptr)
        return 1;

    juce::webclap::registerFont (WebFonts::DejaVuSans_ttf, (size_t) WebFonts::DejaVuSans_ttfSize, true);
    juce::webclap::setDesktop (16, 16, pixelRatio);
    app = new App();
    app->pixelRatio = pixelRatio;
    return 1;
}

/** Returns the number of dirty rectangles to copy to the canvas. */
EMSCRIPTEN_KEEPALIVE int wclap_ui_frame (double timeMs)
{
    if (app == nullptr)
        return 0;

    const auto changed = juce::webclap::tick (timeMs);
    app->tick (timeMs);

    return changed ? (int) juce::webclap::getDirtyRects().size() : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_set_desktop (int width, int height, double pixelRatio)
{
    if (app != nullptr)
        app->pixelRatio = pixelRatio;

    juce::webclap::setDesktop (width, height, pixelRatio);
}

EMSCRIPTEN_KEEPALIVE const uint8_t* wclap_ui_framebuffer() { return juce::webclap::getFramebuffer(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_width()      { return juce::webclap::getFramebufferWidth(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_height()     { return juce::webclap::getFramebufferHeight(); }

/** x, y, width, height per rectangle, physical pixels. */
EMSCRIPTEN_KEEPALIVE const int* wclap_ui_dirty_rects()
{
    return reinterpret_cast<const int*> (juce::webclap::getDirtyRects().data());
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_mouse (int type, float x, float y, int buttons, int modifiers)
{
    juce::webclap::mouse ((juce::webclap::MouseEventType) type, x, y, buttons, modifiers);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_wheel (float x, float y, float deltaX, float deltaY, int isSmooth, int modifiers)
{
    return juce::webclap::wheel (x, y, deltaX, deltaY, isSmooth != 0, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_key (int isDown, int keyCode, int textCharacter, int modifiers)
{
    return juce::webclap::key (isDown != 0, keyCode, (juce::juce_wchar) textCharacter, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_focus (int hasFocus) { juce::webclap::focus (hasFocus != 0); }

EMSCRIPTEN_KEEPALIVE void wclap_ui_clipboard (const char* utf8)
{
    juce::webclap::setClipboardText (juce::String::fromUTF8 (utf8));
}

/** A protocol frame from the DSP side (relayed by the host). */
EMSCRIPTEN_KEEPALIVE void wclap_ui_receive (const uint8_t* data, int size)
{
    if (app != nullptr)
        app->bridge.receive (data, (size_t) size);
}

/** Parameter list as JSON, for test hosts that have no DSP module to ask. Not part of the protocol. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_describe()
{
    static std::string json;

    if (app == nullptr)
        return "[]";

    juce::Array<juce::var> list;

    for (auto* parameter : app->base.getParameters())
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", (juce::int64) juce::webclap::ProcessorBridge::clapIdFor (*parameter));
        object->setProperty ("name", parameter->getName (64));
        object->setProperty ("value", parameter->getValue());
        object->setProperty ("text", parameter->getCurrentValueAsText());
        list.add (juce::var (object));
    }

    json = juce::JSON::toString (juce::var (list), true).toStdString();
    return json.c_str();
}

/** Display text for a normalised value, for the same test hosts. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_value_text (uint32_t clapId, double value)
{
    static std::string text;

    if (app == nullptr)
        return "";

    if (auto* parameter = app->bridge.findParameter (clapId))
        text = parameter->getText ((float) value, 32).toStdString();
    else
        text.clear();

    return text.c_str();
}
}
