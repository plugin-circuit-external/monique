// The engine's module has no editor: what the engine's sources know of its colours, without them.
#pragma once

#include "App.h"

struct MoniqueSynthData;

struct NoColours
{
    void read_from (const juce::XmlElement*) noexcept {}
    void save_to (juce::XmlElement*) const noexcept {}
};

class UiLookAndFeel
{
public:
    void set_synth_data (MoniqueSynthData*) {}
    void clear_synth_data() {}

    NoColours colours;
    BoolParameter show_values_always { false, generate_param_name ("LF", 1, "show_values_always"), generate_short_human_name ("LF", "show_values_always") };
};
