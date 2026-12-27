// The engine's module has no editor.
#pragma once

#include "App.h"

class Monique_Ui_Mainwindow : public juce::AudioProcessorEditor
{
public:
    void triggerAsyncUpdate() {}
};
