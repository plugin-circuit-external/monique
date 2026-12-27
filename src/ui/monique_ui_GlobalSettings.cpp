/*
** Monique is Free and Open Source Software
**
** Monique is made available under the Gnu General Public License, v3.0
** https://www.gnu.org/licenses/gpl-3.0.en.html; The authors of the code
** reserve the right to re-license their contributions under the MIT license in the
** future at the discretion of the project maintainers.
**
** Copyright 2016-2022 by various individuals as described by the git transaction log
**
** All source at: https://github.com/surge-synthesizer/monique-monosynth.git
**
** Monique was a commercial product from 2016-2021, with copyright and ownership
** in that period held by Thomas Arndt at Monoplugs. Thomas made Monique
** open source in December 2021.
*/

#include "monique_ui_GlobalSettings.h"

#include "monique_ui_LookAndFeel.h"
#include "monique_ui_MainWindow.h"
#include "core/monique_core_Datastructures.h"
#include "core/monique_core_Processor.h"

#include <memory>

void Monique_Ui_GlobalSettings::refresh() noexcept
{
    if (!combo_theme->hasKeyboardFocus(false) && combo_theme->isTextEditable())
    {
        combo_theme->setEditableText(false);
    }

    toggle_animate_input_env->setToggleState(synth_data->animate_envs, juce::dontSendNotification);
    toggle_show_tooltips->setToggleState(synth_data->show_tooltips, juce::dontSendNotification);
    toggle_animate_sliders->setToggleState(synth_data->animate_sliders, juce::dontSendNotification);

    // COLOURS
    if (!block_colour_update)
    {
        if (!label->isBeingEdited())
        {
            label->setText(colour_selector->getCurrentColour().toString(),
                           juce::dontSendNotification);
        }

        bool repaint_buttons = force_repaint;
        force_repaint = false;
        // if( button_current_editor_color->isVisible() )
        {

            if (current_edited_colour)
            {
                *current_edited_colour = colour_selector->getCurrentColour();
            }

            if (last_repainted_colour != *current_edited_colour)
            {
                colour_selector->setColour(juce::ColourSelector::backgroundColourId,
                                           editable_theme->area_colour);
                last_repainted_colour = *current_edited_colour;
                if (toggle_for_all->getToggleState()) // and editable_theme !=
                                                      // &look_and_feel->colours.get_theme(
                                                      // COLOUR_THEMES::BG_THEME ) )
                {
                    for (int i = 0; i != COLOUR_THEMES::SUM_OF; ++i)
                    {
                        if (i == BG_THEME)
                        {
                            continue;
                        }

                        SectionTheme &theme =
                            look_and_feel->colours.get_theme(static_cast<COLOUR_THEMES>(i));
                        juce::Colour &colour = theme.get_color(current_colour);

                        colour = last_repainted_colour;
                    }
                }

                repaint_buttons = true;
                get_editor()->repaint();
                colour_selector->repaint();
            }
        }
        if (repaint_buttons)
        {
#define COLOUR_BUTTON_REFRESH(button, color_code_)                                                 \
    button->getProperties().set(VAR_INDEX_COLOUR_THEME, editable_theme->id);                       \
    button->getProperties().set(VAR_INDEX_BUTTON_AMP, color_code_);                                \
    button->repaint();

            COLOUR_BUTTON_REFRESH(button_colour_background, COLOUR_CODES::AREA_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_labels, COLOUR_CODES::AREA_FONT_COLOUR);

            COLOUR_BUTTON_REFRESH(button_colour_slider_disabled,
                                  COLOUR_CODES::DISABLED_SLIDER_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_slider_bg, COLOUR_CODES::SLIDER_BACKGROUND_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_slider_1, COLOUR_CODES::VALUE_SLIDER_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_slider_2, COLOUR_CODES::VALUE_SLIDER_2_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_slider_mod, COLOUR_CODES::MOD_SLIDER_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_buttons_on, COLOUR_CODES::BUTTON_ON_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_buttons_font_on,
                                  COLOUR_CODES::BUTTON_ON_FONT_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_buttons_off, COLOUR_CODES::BUTTON_OFF_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_buttons_font_off,
                                  COLOUR_CODES::BUTTON_OFF_FONT_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_buttons_on, COLOUR_CODES::BUTTON_ON_COLOUR);
            COLOUR_BUTTON_REFRESH(button_colour_oszi_1, COLOUR_CODES::OSZI_1);
            COLOUR_BUTTON_REFRESH(button_colour_oszi_2, COLOUR_CODES::OSZI_2);
            COLOUR_BUTTON_REFRESH(button_colour_oszi_3, COLOUR_CODES::OSZI_3);

            button_colour_bg->repaint();
            button_colour_bg_svg_1->repaint();
            button_colour_bg_svg_2->repaint();
            button_colour_bg_svg_3->repaint();
            button_colour_bg_svg_4->repaint();
            button_colour_bg_svg_5->repaint();
            button_colour_bg_svg_6->repaint();
            button_colour_bg_svg_7->repaint();

            label_section__->getProperties().set(VAR_INDEX_COLOUR_THEME, editable_theme->id);
            label_section__->repaint();
            label_slider__->getProperties().set(VAR_INDEX_COLOUR_THEME, editable_theme->id);
            label_slider__->repaint();
            label_buttons__->getProperties().set(VAR_INDEX_COLOUR_THEME, editable_theme->id);
            label_buttons__->repaint();
        }
    }
}

void Monique_Ui_GlobalSettings::open_colour_selector(COLOUR_CODES code_)
{
    current_colour = code_;
    last_repainted_colour = editable_theme->get_color(current_colour);

    colour_selector->setCurrentColour(last_repainted_colour);
    colour_selector->setColour(juce::ColourSelector::backgroundColourId,
                               editable_theme->area_colour);
    current_edited_colour = &editable_theme->get_color(current_colour);

#define RESIZE_SELECTOR(button)                                                                    \
    selected_element_marker->setBounds(1.0f + button->getX(), 1.0f + button->getY(),               \
                                       0.4f * button_colour_background->getHeight(),               \
                                       0.4f * button_colour_background->getHeight());
    switch (code_)
    {
    case COLOUR_CODES::AREA_COLOUR:
        RESIZE_SELECTOR(button_colour_background) break;
    case COLOUR_CODES::AREA_FONT_COLOUR:
        RESIZE_SELECTOR(button_colour_labels) break;
    case COLOUR_CODES::VALUE_SLIDER_COLOUR:
        RESIZE_SELECTOR(button_colour_slider_1) break;
    case COLOUR_CODES::VALUE_SLIDER_2_COLOUR:
        RESIZE_SELECTOR(button_colour_slider_2) break;
    case COLOUR_CODES::MOD_SLIDER_COLOUR:
        RESIZE_SELECTOR(button_colour_slider_mod) break;
    case COLOUR_CODES::DISABLED_SLIDER_COLOUR:
        RESIZE_SELECTOR(button_colour_slider_disabled) break;
    case COLOUR_CODES::SLIDER_BACKGROUND_COLOUR:
        RESIZE_SELECTOR(button_colour_slider_bg) break;
    case COLOUR_CODES::BUTTON_ON_COLOUR:
        RESIZE_SELECTOR(button_colour_buttons_on) break;
    case COLOUR_CODES::BUTTON_ON_FONT_COLOUR:
        RESIZE_SELECTOR(button_colour_buttons_font_on) break;
    case COLOUR_CODES::BUTTON_OFF_COLOUR:
        RESIZE_SELECTOR(button_colour_buttons_off) break;
    case COLOUR_CODES::BUTTON_OFF_FONT_COLOUR:
        RESIZE_SELECTOR(button_colour_buttons_font_off) break;
    case COLOUR_CODES::OSZI_1:
        RESIZE_SELECTOR(button_colour_oszi_1) break;
    case COLOUR_CODES::OSZI_2:
        RESIZE_SELECTOR(button_colour_oszi_2) break;
    case COLOUR_CODES::OSZI_3:
        RESIZE_SELECTOR(button_colour_oszi_3) break;
    }
#undef RESIZE_SELECTOR
#define RESIZE_SELECTOR(button)                                                                    \
    selected_section_marker->setBounds(1.0f + button->getX(), 1.0f + button->getY(),               \
                                       0.4f * button_colour_background->getHeight(),               \
                                       0.4f * button_colour_background->getHeight());
    switch (editable_theme->id)
    {
    case COLOUR_THEMES::BG_THEME:
        RESIZE_SELECTOR(button_colour_bg) break;
    case COLOUR_THEMES::OSC_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_7) break;
    case COLOUR_THEMES::FM_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_2) break;
    case COLOUR_THEMES::FILTER_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_1) break;
    case COLOUR_THEMES::MORPH_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_5) break;
    case COLOUR_THEMES::FX_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_3) break;
    case COLOUR_THEMES::MASTER_THEME:
        RESIZE_SELECTOR(button_colour_bg_svg_6) break;
        // case COLOUR_THEMES::ARP_THEME :
    default:
        RESIZE_SELECTOR(button_colour_bg_svg_4) break;
    }
#undef RESIZE_SELECTOR

    colour_selector->repaint();
}

void Monique_Ui_GlobalSettings::update_colour_presets()
{
    combo_theme->clear(juce::dontSendNotification);

    const auto &present_themes = synth_data->get_themes();
    combo_theme->addItemList(present_themes, 1);
    const auto applied_theme_name = synth_data->get_current_theme();
    const int applied_theme_index = present_themes.indexOf(applied_theme_name);
    if (const auto theme_still_exists = applied_theme_index != -1)
    {
        combo_theme->setSelectedId(applied_theme_index + 1, juce::dontSendNotification);
    }
    else
    {
        combo_theme->setText(juce::String("MISS: ") + applied_theme_name,
                             juce::dontSendNotification);
    }
}

//==============================================================================
Monique_Ui_GlobalSettings::Monique_Ui_GlobalSettings(Monique_Ui_Refresher *ui_refresher_,
                                                     Monique_Ui_Mainwindow *parent_)
    : Monique_Ui_Refreshable(ui_refresher_), original_w(1465), original_h(180)
{
    editable_theme = &ui_refresher_->look_and_feel->colours.get_theme(COLOUR_THEMES::BG_THEME);
    current_colour = COLOUR_CODES::AREA_COLOUR;
    force_repaint = true;
    colour_clipboard = 0xffffffff;
    block_colour_update = false;
    parent = parent_;

    label_ui_headline_9 = std::make_unique<juce::Label>(
        "DL", juce::String());
    addAndMakeVisible(*label_ui_headline_9);
    label_ui_headline_9->setFont(juce::Font(30.00f, juce::Font::plain));
    label_ui_headline_9->setJustificationType(juce::Justification::centredLeft);
    label_ui_headline_9->setEditable(false, false, false);
    label_ui_headline_9->setColour(juce::Label::textColourId, juce::Colour(0xff1111ff));
    label_ui_headline_9->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_ui_headline_9->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_ui_headline_3 = std::make_unique<juce::Label>("DL", TRANS("Aus Liebe zur Musik."));
    addAndMakeVisible(*label_ui_headline_3);
    label_ui_headline_3->setFont(juce::Font(30.00f, juce::Font::plain));
    label_ui_headline_3->setJustificationType(juce::Justification::centredLeft);
    label_ui_headline_3->setEditable(false, false, false);
    label_ui_headline_3->setColour(juce::Label::textColourId, juce::Colour(0xff1111ff));
    label_ui_headline_3->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_ui_headline_3->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_ui_headline_7 = std::make_unique<juce::Label>("DL", TRANS("Thomas Arndt | Monoplugs"));
    addAndMakeVisible(*label_ui_headline_7);
    label_ui_headline_7->setFont(juce::Font(30.00f, juce::Font::plain));
    label_ui_headline_7->setJustificationType(juce::Justification::centredLeft);
    label_ui_headline_7->setEditable(false, false, false);
    label_ui_headline_7->setColour(juce::Label::textColourId, juce::Colour(0xff1111ff));
    label_ui_headline_7->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_ui_headline_7->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    image_vst = std::make_unique<juce::ImageButton>("new button");
    addAndMakeVisible(*image_vst);
    image_vst->setButtonText(juce::String());

    button_colour_bg = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg);
    button_colour_bg->setTooltip(TRANS("Click to edit the colours of the background section."));
    button_colour_bg->setButtonText(juce::String());
    button_colour_bg->addListener(this);

    button_colour_background = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_background);
    button_colour_background->setTooltip(TRANS("Section BACKGROUND"));
    button_colour_background->setButtonText(TRANS("B"));
    button_colour_background->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_background->addListener(this);

    label_buttons__ = std::make_unique<juce::Label>(juce::String(), TRANS("Buttons\n"));
    addAndMakeVisible(*label_buttons__);
    label_buttons__->setTooltip(
        TRANS("Click a button on the right to change the colour for this element."));
    label_buttons__->setFont(juce::Font(30.00f, juce::Font::plain));
    label_buttons__->setJustificationType(juce::Justification::centredRight);
    label_buttons__->setEditable(false, false, false);
    label_buttons__->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_buttons__->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_buttons__->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_slider__ = std::make_unique<juce::Label>(juce::String(), TRANS("Sliders"));
    addAndMakeVisible(*label_slider__);
    label_slider__->setTooltip(
        TRANS("Click a button on the right to change the colour for this element."));
    label_slider__->setFont(juce::Font(30.00f, juce::Font::plain));
    label_slider__->setJustificationType(juce::Justification::centredRight);
    label_slider__->setEditable(false, false, false);
    label_slider__->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_slider__->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_slider__->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_section__ = std::make_unique<juce::Label>(juce::String(), TRANS("Section"));
    addAndMakeVisible(*label_section__);
    label_section__->setTooltip(
        TRANS("Click a button on the right to change the colour for this element."));
    label_section__->setFont(juce::Font(30.00f, juce::Font::plain));
    label_section__->setJustificationType(juce::Justification::centredRight);
    label_section__->setEditable(false, false, false);
    label_section__->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_section__->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_section__->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_2 = std::make_unique<juce::Label>(juce::String(), TRANS("CPU"));
    addAndMakeVisible(*label_2);
    label_2->setFont(juce::Font(30.00f, juce::Font::plain));
    label_2->setJustificationType(juce::Justification::centredRight);
    label_2->setEditable(false, false, false);
    label_2->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_2->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_2->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_cpu_usage = std::make_unique<juce::Label>(juce::String(), TRANS("20%"));
    addAndMakeVisible(*label_cpu_usage);
    label_cpu_usage->setFont(juce::Font(30.00f, juce::Font::plain));
    label_cpu_usage->setJustificationType(juce::Justification::centredLeft);
    label_cpu_usage->setEditable(false, false, false);
    label_cpu_usage->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_cpu_usage->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_cpu_usage->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_16 = std::make_unique<juce::Label>(juce::String(), TRANS("ANI-ENV\'S"));
    addAndMakeVisible(*label_16);
    label_16->setTooltip(TRANS("Turn amp animations on buttons on or off."));
    label_16->setFont(juce::Font(30.00f, juce::Font::plain));
    label_16->setJustificationType(juce::Justification::centredLeft);
    label_16->setEditable(false, false, false);
    label_16->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_16->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_16->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    toggle_animate_input_env = std::make_unique<juce::ToggleButton>(juce::String());
    addAndMakeVisible(*toggle_animate_input_env);
    toggle_animate_input_env->setTooltip(TRANS("Turn amp animations on buttons on or off."));
    toggle_animate_input_env->addListener(this);

    label_18 = std::make_unique<juce::Label>(juce::String(), TRANS("TOOLTIPS"));
    addAndMakeVisible(*label_18);
    label_18->setTooltip(TRANS("Turn tooltips on or off.\n"
                               "\n"
                               "Press the \"CTRL\" + \"h\" on your keyboard to show the tooltip if "
                               "this option is turned off."));
    label_18->setFont(juce::Font(30.00f, juce::Font::plain));
    label_18->setJustificationType(juce::Justification::centredLeft);
    label_18->setEditable(false, false, false);
    label_18->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_18->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_18->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    toggle_show_tooltips = std::make_unique<juce::ToggleButton>(juce::String());
    addAndMakeVisible(*toggle_show_tooltips);
    toggle_show_tooltips->setTooltip(TRANS("Turn tooltips on or off.\n"
                                           "\n"
                                           "Press the \"CTRL\" + \"h\" on your keyboard to show "
                                           "the tooltip if this option is turned off."));
    toggle_show_tooltips->addListener(this);

    label_ui_headline_2 = std::make_unique<juce::Label>(juce::String(), TRANS("MISC"));
    addAndMakeVisible(*label_ui_headline_2);
    label_ui_headline_2->setFont(juce::Font(30.00f, juce::Font::plain));
    label_ui_headline_2->setJustificationType(juce::Justification::centred);
    label_ui_headline_2->setEditable(false, false, false);
    label_ui_headline_2->setColour(juce::Label::textColourId, juce::Colour(0xff050505));
    label_ui_headline_2->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_ui_headline_2->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    button_colour_buttons_on = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_buttons_on);
    button_colour_buttons_on->setTooltip(TRANS("Button ON"));
    button_colour_buttons_on->setButtonText(TRANS("O"));
    button_colour_buttons_on->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_buttons_on->addListener(this);

    button_colour_slider_1 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_slider_1);
    button_colour_slider_1->setTooltip(TRANS("FRONT slider"));
    button_colour_slider_1->setButtonText(TRANS("1"));
    button_colour_slider_1->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_slider_1->addListener(this);

    button_colour_slider_2 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_slider_2);
    button_colour_slider_2->setTooltip(TRANS("BACK slider"));
    button_colour_slider_2->setButtonText(TRANS("2"));
    button_colour_slider_2->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_slider_2->addListener(this);

    button_colour_slider_mod = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_slider_mod);
    button_colour_slider_mod->setTooltip(TRANS("MODULATION slider (back)"));
    button_colour_slider_mod->setButtonText(TRANS("M"));
    button_colour_slider_mod->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_slider_mod->addListener(this);

    button_colour_buttons_font_on = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_buttons_font_on);
    button_colour_buttons_font_on->setTooltip(TRANS("Button font ON "));
    button_colour_buttons_font_on->setButtonText(TRANS("F"));
    button_colour_buttons_font_on->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_buttons_font_on->addListener(this);

    button_colour_labels = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_labels);
    button_colour_labels->setTooltip(TRANS("Section FONT"));
    button_colour_labels->setButtonText(TRANS("F"));
    button_colour_labels->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_labels->addListener(this);

    label_ui_headline_6 = std::make_unique<juce::Label>(juce::String(), TRANS("AUDIO & CPU"));
    addAndMakeVisible(*label_ui_headline_6);
    label_ui_headline_6->setFont(juce::Font(30.00f, juce::Font::plain));
    label_ui_headline_6->setJustificationType(juce::Justification::centred);
    label_ui_headline_6->setEditable(false, false, false);
    label_ui_headline_6->setColour(juce::Label::textColourId, juce::Colour(0xff050505));
    label_ui_headline_6->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_ui_headline_6->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    button_replace_preset = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_replace_preset);
    button_replace_preset->setTooltip(TRANS("Replace this theme."));
    button_replace_preset->setButtonText(TRANS("SAVE"));
    button_replace_preset->addListener(this);

    button_save_as_preset = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_save_as_preset);
    button_save_as_preset->setTooltip(TRANS("Save theme under new name."));
    button_save_as_preset->setButtonText(TRANS("SAVE AS"));
    button_save_as_preset->addListener(this);

    label_6 = std::make_unique<juce::Label>(juce::String(), TRANS("ANI-MORPH"));
    addAndMakeVisible(*label_6);
    label_6->setTooltip(TRANS("Turn morph animations on sliders on or off."));
    label_6->setFont(juce::Font(30.00f, juce::Font::plain));
    label_6->setJustificationType(juce::Justification::centredLeft);
    label_6->setEditable(false, false, false);
    label_6->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_6->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_6->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    toggle_animate_sliders = std::make_unique<juce::ToggleButton>(juce::String());
    addAndMakeVisible(*toggle_animate_sliders);
    toggle_animate_sliders->setTooltip(TRANS("Turn morph animations on sliders on or off."));
    toggle_animate_sliders->addListener(this);

    button_colour_bg_svg_1 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_1);
    button_colour_bg_svg_1->setTooltip(TRANS("Click to edit the colours of the FILTER section."));
    button_colour_bg_svg_1->setButtonText(TRANS("FLT"));
    button_colour_bg_svg_1->setConnectedEdges(juce::Button::ConnectedOnLeft |
                                              juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_1->addListener(this);

    button_colour_bg_svg_2 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_2);
    button_colour_bg_svg_2->setTooltip(TRANS("Click to edit the colours of the FM section."));
    button_colour_bg_svg_2->setButtonText(TRANS("FM"));
    button_colour_bg_svg_2->setConnectedEdges(juce::Button::ConnectedOnRight |
                                              juce::Button::ConnectedOnTop |
                                              juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_2->addListener(this);

    button_colour_bg_svg_3 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_3);
    button_colour_bg_svg_3->setTooltip(TRANS("Click to edit the colours of the FX/EQ section."));
    button_colour_bg_svg_3->setButtonText(TRANS("FX/EQ"));
    button_colour_bg_svg_3->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_3->addListener(this);

    button_colour_bg_svg_4 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_4);
    button_colour_bg_svg_4->setTooltip(TRANS("Click to edit the colours of the ARP section."));
    button_colour_bg_svg_4->setButtonText(TRANS("ARP"));
    button_colour_bg_svg_4->setConnectedEdges(juce::Button::ConnectedOnTop);
    button_colour_bg_svg_4->addListener(this);

    button_colour_bg_svg_5 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_5);
    button_colour_bg_svg_5->setTooltip(TRANS("Click to edit the colours of the MORPH section."));
    button_colour_bg_svg_5->setButtonText(TRANS("MO"));
    button_colour_bg_svg_5->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_5->addListener(this);

    button_colour_bg_svg_6 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_6);
    button_colour_bg_svg_6->setTooltip(
        TRANS("Click to edit the colours of the MASTER OUT section."));
    button_colour_bg_svg_6->setButtonText(TRANS("V"));
    button_colour_bg_svg_6->setConnectedEdges(juce::Button::ConnectedOnLeft |
                                              juce::Button::ConnectedOnTop |
                                              juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_6->addListener(this);

    button_colour_bg_svg_7 = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_bg_svg_7);
    button_colour_bg_svg_7->setTooltip(TRANS("Click to edit the colours of the OSC section."));
    button_colour_bg_svg_7->setButtonText(TRANS("O"));
    button_colour_bg_svg_7->setConnectedEdges(juce::Button::ConnectedOnRight |
                                              juce::Button::ConnectedOnBottom);
    button_colour_bg_svg_7->addListener(this);

    copy = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*copy);
    copy->setTooltip(TRANS("Copy current colour to clipboard."));
    copy->setButtonText(TRANS("COPY"));
    copy->addListener(this);
    copy->setColour(juce::TextButton::buttonColourId, juce::Colours::cornflowerblue);
    copy->setColour(juce::TextButton::buttonOnColourId, juce::Colours::green);
    copy->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    copy->setColour(juce::TextButton::textColourOffId, juce::Colours::black);

    past = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*past);
    past->setTooltip(TRANS("Paste colour from clipboard."));
    past->setButtonText(TRANS("PASTE"));
    past->addListener(this);
    past->setColour(juce::TextButton::buttonColourId, juce::Colours::blueviolet);
    past->setColour(juce::TextButton::buttonOnColourId, juce::Colours::green);
    past->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    past->setColour(juce::TextButton::textColourOffId, juce::Colours::black);

    button_colour_buttons_off = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_buttons_off);
    button_colour_buttons_off->setTooltip(TRANS("Button OFF or BACKGROUND"));
    button_colour_buttons_off->setButtonText(TRANS("B"));
    button_colour_buttons_off->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_buttons_off->addListener(this);

    button_colour_buttons_font_off = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_buttons_font_off);
    button_colour_buttons_font_off->setTooltip(TRANS("Button font OFF"));
    button_colour_buttons_font_off->setButtonText(TRANS("F"));
    button_colour_buttons_font_off->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_buttons_font_off->addListener(this);

    button_colour_slider_bg = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_slider_bg);
    button_colour_slider_bg->setTooltip(TRANS("Slider BACKGROUND"));
    button_colour_slider_bg->setButtonText(TRANS("B"));
    button_colour_slider_bg->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_slider_bg->addListener(this);

    button_remove_preset = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_remove_preset);
    button_remove_preset->setTooltip(TRANS("Delete selected theme."));
    button_remove_preset->setButtonText(TRANS("DELETE"));
    button_remove_preset->addListener(this);

    label_11 = std::make_unique<juce::Label>(juce::String(), TRANS("FOR ALL"));
    addAndMakeVisible(*label_11);
    label_11->setTooltip(
        TRANS("Enable this option to change colours for an element over all sections."));
    label_11->setFont(juce::Font(30.00f, juce::Font::plain));
    label_11->setJustificationType(juce::Justification::centredLeft);
    label_11->setEditable(false, false, false);
    label_11->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_11->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_11->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    toggle_for_all = std::make_unique<juce::ToggleButton>(juce::String());
    addAndMakeVisible(*toggle_for_all);
    toggle_for_all->setTooltip(
        TRANS("Enable this option to change colours for an element over all sections."));
    toggle_for_all->addListener(this);

    copy2 = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*copy2);
    copy2->setTooltip(TRANS("Copy this section colours to clipboard."));
    copy2->setButtonText(TRANS("COPY"));
    copy2->addListener(this);
    copy2->setColour(juce::TextButton::buttonColourId, juce::Colours::cornflowerblue);
    copy2->setColour(juce::TextButton::buttonOnColourId, juce::Colours::green);
    copy2->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    copy2->setColour(juce::TextButton::textColourOffId, juce::Colours::black);

    past2 = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*past2);
    past2->setTooltip(TRANS("Paste section colours from clipboard."));
    past2->setButtonText(TRANS("PASTE"));
    past2->addListener(this);
    past2->setColour(juce::TextButton::buttonColourId, juce::Colours::blueviolet);
    past2->setColour(juce::TextButton::buttonOnColourId, juce::Colours::green);
    past2->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    past2->setColour(juce::TextButton::textColourOffId, juce::Colours::black);

    button_colour_slider_disabled = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*button_colour_slider_disabled);
    button_colour_slider_disabled->setTooltip(TRANS("Slider DISABLED (currently in background)"));
    button_colour_slider_disabled->setButtonText(TRANS("D"));
    button_colour_slider_disabled->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_slider_disabled->addListener(this);

    label_section = std::make_unique<juce::Label>(juce::String(), TRANS("SECTION: Background"));
    addAndMakeVisible(*label_section);
    label_section->setFont(juce::Font(30.00f, juce::Font::plain));
    label_section->setJustificationType(juce::Justification::centred);
    label_section->setEditable(false, false, false);
    label_section->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_section->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_section->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_colour =
        std::make_unique<juce::Label>(juce::String(), TRANS("ELEMENT: Section Background"));
    addAndMakeVisible(*label_colour);
    label_colour->setFont(juce::Font(30.00f, juce::Font::plain));
    label_colour->setJustificationType(juce::Justification::centred);
    label_colour->setEditable(false, false, false);
    label_colour->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_colour->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_colour->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    colour_selector =
        std::make_unique<juce::ColourSelector>(juce::ColourSelector::showColourspace, 2, 4);
    addAndMakeVisible(*colour_selector);

    label_colour2 = std::make_unique<juce::Label>(juce::String(), TRANS("COLOUR SELECTOR"));
    addAndMakeVisible(*label_colour);
    label_colour2->setFont(juce::Font(30.00f, juce::Font::plain));
    label_colour2->setJustificationType(juce::Justification::centred);
    label_colour2->setEditable(false, false, false);
    label_colour2->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_colour2->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_colour2->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    label_section2 = std::make_unique<juce::Label>(juce::String(), TRANS("THEMES"));
    addAndMakeVisible(*label_section2);
    label_section2->setFont(juce::Font(30.00f, juce::Font::plain));
    label_section2->setJustificationType(juce::Justification::centred);
    label_section2->setEditable(false, false, false);
    label_section2->setColour(juce::Label::textColourId, juce::Colour(0xffff3b00));
    label_section2->setColour(juce::TextEditor::textColourId, juce::Colour(0xffff3b00));
    label_section2->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));

    combo_theme = std::make_unique<juce::ComboBox>(juce::String());
    addAndMakeVisible(*combo_theme);
    combo_theme->setTooltip(TRANS("Select and load a colour preset."));
    combo_theme->setEditableText(true);
    combo_theme->setJustificationType(juce::Justification::centredLeft);
    combo_theme->setTextWhenNothingSelected(TRANS("DEFAULT"));
    combo_theme->setTextWhenNoChoicesAvailable(TRANS("EMPTY BANK"));
    combo_theme->addListener(this);

    label = std::make_unique<juce::Label>("new label", TRANS("FFFFFFFF\n"));
    addAndMakeVisible(*label);
    label->setTooltip(TRANS("Paste your RGB colour code here."));
    label->setFont(juce::Font(15.00f, juce::Font::plain));
    label->setJustificationType(juce::Justification::centred);
    label->setEditable(true, true, false);
    label->setColour(juce::TextEditor::textColourId, juce::Colours::black);
    label->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0x00000000));
    label->addListener(this);

    button_colour_oszi_1 = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*button_colour_oszi_1);
    button_colour_oszi_1->setTooltip(
        TRANS("Oscilloscope 1 (Background of the Oszi  (BG-Section))"));
    button_colour_oszi_1->setButtonText(TRANS("O1"));
    button_colour_oszi_1->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_oszi_1->addListener(this);

    button_colour_oszi_2 = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*button_colour_oszi_2);
    button_colour_oszi_2->setTooltip(TRANS("Oscilloscope 2 (only: Filter 2, OSC 2, Amp ENV)"));
    button_colour_oszi_2->setButtonText(TRANS("O2"));
    button_colour_oszi_2->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_oszi_2->addListener(this);

    button_colour_oszi_3 = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*button_colour_oszi_3);
    button_colour_oszi_3->setTooltip(TRANS("Oscilloscope 3 (only: Filter 3, OSC 3)"));
    button_colour_oszi_3->setButtonText(TRANS("O3"));
    button_colour_oszi_3->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    button_colour_oszi_3->addListener(this);

    selected_section_marker = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*selected_section_marker);
    selected_section_marker->setButtonText(juce::String());
    selected_section_marker->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    selected_section_marker->addListener(this);
    selected_section_marker->setColour(juce::TextButton::buttonColourId, juce::Colours::red);

    selected_element_marker = std::make_unique<juce::TextButton>("new button");
    addAndMakeVisible(*selected_element_marker);
    selected_element_marker->setButtonText(juce::String());
    selected_element_marker->setConnectedEdges(
        juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight |
        juce::Button::ConnectedOnTop | juce::Button::ConnectedOnBottom);
    selected_element_marker->addListener(this);
    selected_element_marker->setColour(juce::TextButton::buttonColourId, juce::Colours::red);

    credits_poper = std::make_unique<CreditsPoper>(parent_, true);
    addAndMakeVisible(*credits_poper);

    close = std::make_unique<juce::TextButton>(juce::String());
    addAndMakeVisible(*close);
    close->setTooltip(TRANS("Close setup."));
    close->setButtonText(TRANS("X"));
    close->addListener(this);
    close->setColour(juce::TextButton::buttonColourId, juce::Colours::red);
    close->setColour(juce::TextButton::buttonOnColourId, juce::Colours::red);
    close->setColour(juce::TextButton::textColourOnId, juce::Colours::black);
    close->setColour(juce::TextButton::textColourOffId, juce::Colours::black);

    if (is_standalone())
    {
        label_ui_headline_3->setVisible(false);
        label_ui_headline_7->setVisible(false);
        label_ui_headline_9->setVisible(false);
        credits_poper->setVisible(false);
        image_vst->setVisible(false);

        label_ui_headline_6->setText("AUDIO & CPU", juce::dontSendNotification);
    }
    else
    {
        label_2->setVisible(false);
        label_cpu_usage->setVisible(false);

        label_ui_headline_6->setText(juce::String("MONIQUE ") +
                                         juce::String(ProjectInfo::versionString),
                                     juce::dontSendNotification);
    }

    /// COLOURS
    for (int i = 0; i != getNumChildComponents(); ++i)
    {
        juce::Component *child = getChildComponent(i);
        child->setOpaque(true);
        child->getProperties().set(VAR_INDEX_COLOUR_THEME, COLOUR_THEMES::SETUP_THEME);
        if (juce::Slider *slider = dynamic_cast<juce::Slider *>(child))
        {
            slider->getProperties().set(VAR_INDEX_SLIDER_TYPE, VALUE_SLIDER);
        }
    }
    setOpaque(true);
    selected_section_marker->setOpaque(false);
    selected_section_marker->setOpaque(false);
    label_colour2->setOpaque(false);
    label_colour->setOpaque(false);
    label_section2->setOpaque(false);
    label_section->setOpaque(false);
    {
        current_edited_colour = nullptr;

        button_colour_bg->getProperties().set(VAR_INDEX_COLOUR_THEME, COLOUR_THEMES::BG_THEME);
        button_colour_bg->getProperties().set(VAR_INDEX_BUTTON_AMP, COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_1->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::FILTER_THEME);
        button_colour_bg_svg_1->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_2->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::FM_THEME);
        button_colour_bg_svg_2->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_3->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::FX_THEME);
        button_colour_bg_svg_3->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_4->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::ARP_THEME);
        button_colour_bg_svg_4->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_5->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::MORPH_THEME);
        button_colour_bg_svg_5->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_6->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::MASTER_THEME);
        button_colour_bg_svg_6->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);
        button_colour_bg_svg_7->getProperties().set(VAR_INDEX_COLOUR_THEME,
                                                    COLOUR_THEMES::OSC_THEME);
        button_colour_bg_svg_7->getProperties().set(VAR_INDEX_BUTTON_AMP,
                                                    COLOUR_CODES::AREA_COLOUR);

        selected_section_marker->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
        selected_element_marker->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
        selected_section_marker->setInterceptsMouseClicks(false, false);
        selected_element_marker->setInterceptsMouseClicks(false, false);
        copy2->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
        past2->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
        copy->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
        past->getProperties().set(VAR_INDEX_OVERRIDE_BUTTON_COLOUR, true);
    }

    image_vst->setOpaque(false);
    label_ui_headline_2->setOpaque(false);
    label_ui_headline_6->setOpaque(false);
    label_11->setOpaque(false);
    label_section__->setOpaque(false);
    label_slider__->setOpaque(false);
    label_buttons__->setOpaque(false);
    credits_poper->setOpaque(false);

    update_colour_presets();

    /*

    setSize (1465, 380);

    */
}

Monique_Ui_GlobalSettings::~Monique_Ui_GlobalSettings()
{
    label_ui_headline_9 = nullptr;
    label_ui_headline_3 = nullptr;
    label_ui_headline_7 = nullptr;
    image_vst = nullptr;
    button_colour_bg = nullptr;
    button_colour_background = nullptr;
    label_buttons__ = nullptr;
    label_slider__ = nullptr;
    label_section__ = nullptr;
    label_2 = nullptr;
    label_cpu_usage = nullptr;
    label_16 = nullptr;
    toggle_animate_input_env = nullptr;
    label_18 = nullptr;
    toggle_show_tooltips = nullptr;
    label_ui_headline_2 = nullptr;
    button_colour_buttons_on = nullptr;
    button_colour_slider_1 = nullptr;
    button_colour_slider_2 = nullptr;
    button_colour_slider_mod = nullptr;
    button_colour_buttons_font_on = nullptr;
    button_colour_labels = nullptr;
    label_ui_headline_6 = nullptr;
    button_replace_preset = nullptr;
    button_save_as_preset = nullptr;
    label_6 = nullptr;
    toggle_animate_sliders = nullptr;
    button_colour_bg_svg_1 = nullptr;
    button_colour_bg_svg_2 = nullptr;
    button_colour_bg_svg_3 = nullptr;
    button_colour_bg_svg_4 = nullptr;
    button_colour_bg_svg_5 = nullptr;
    button_colour_bg_svg_6 = nullptr;
    button_colour_bg_svg_7 = nullptr;
    copy = nullptr;
    past = nullptr;
    button_colour_buttons_off = nullptr;
    button_colour_buttons_font_off = nullptr;
    button_colour_slider_bg = nullptr;
    button_remove_preset = nullptr;
    label_11 = nullptr;
    toggle_for_all = nullptr;
    copy2 = nullptr;
    past2 = nullptr;
    button_colour_slider_disabled = nullptr;
    label_section = nullptr;
    label_colour = nullptr;
    colour_selector = nullptr;
    label_colour2 = nullptr;
    label_section2 = nullptr;
    combo_theme = nullptr;
    label = nullptr;
    button_colour_oszi_1 = nullptr;
    button_colour_oszi_2 = nullptr;
    button_colour_oszi_3 = nullptr;
    selected_section_marker = nullptr;
    selected_element_marker = nullptr;
    credits_poper = nullptr;
    close = nullptr;
}

//==============================================================================
void Monique_Ui_GlobalSettings::paint(juce::Graphics &g)
{
#include "mono_ui_includeHacks_BEGIN.h"
    WIDTH_AND_HIGHT_FACTORS

    g.fillAll(Colour(0xff050505));

    g.setColour(Colour(0xffffff11));
    g.fillRect(420, 10, 30, 30);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(181.0f, 0.0f, 248.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(10.0f, 0.0f, 169.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(1126.0f, 0.0f, 324.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(441.0f, 0.0f, 288.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRect(720, 10, 30, 30);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(741.0f, 0.0f, 248.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRoundedRectangle(1001.0f, 0.0f, 123.0f, 250.0f, 10.000f);

    g.setColour(Colour(0xffffff11));
    g.fillRect(980, 10, 30, 30);
}

void Monique_Ui_GlobalSettings::resized()
{
    WIDTH_AND_HIGHT_FACTORS

    label_ui_headline_9->setBounds(1150, 130, 290, 30);
    label_ui_headline_3->setBounds(1150, 50, 190, 30);
    label_ui_headline_7->setBounds(1150, 80, 190, 30);
    image_vst->setBounds(1340, 60, 90, 60);
    button_colour_bg->setBounds(200, 40, 210, 120);
    button_colour_background->setBounds(540, 40, 30, 30);
    label_buttons__->setBounds(450, 100, 80, 30);
    label_slider__->setBounds(450, 70, 80, 30);
    label_section__->setBounds(450, 40, 80, 30);
    label_2->setBounds(1295, 90, 60, 30);
    label_cpu_usage->setBounds(1355, 90, 80, 33);
    label_16->setBounds(60, 50, 100, 30);
    toggle_animate_input_env->setBounds(30, 50, 33, 30);
    label_18->setBounds(60, 130, 100, 30);
    toggle_show_tooltips->setBounds(30, 130, 33, 33);
    label_ui_headline_2->setBounds(10, 0, 170, 30);
    button_colour_buttons_on->setBounds(540, 100, 30, 30);
    button_colour_slider_1->setBounds(540, 70, 30, 30);
    button_colour_slider_2->setBounds(580, 70, 30, 30);
    button_colour_slider_mod->setBounds(610, 70, 30, 30);
    button_colour_buttons_font_on->setBounds(570, 100, 30, 30);
    button_colour_labels->setBounds(570, 40, 30, 30);
    label_ui_headline_6->setBounds(1130, 0, 315, 30);
    button_replace_preset->setBounds(1020, 75, 85, 30);
    button_save_as_preset->setBounds(1020, 105, 85, 30);
    label_6->setBounds(60, 90, 100, 30);
    toggle_animate_sliders->setBounds(30, 90, 33, 33);
    button_colour_bg_svg_1->setBounds(250, 50, 150, 30);
    button_colour_bg_svg_2->setBounds(210, 80, 40, 30);
    button_colour_bg_svg_3->setBounds(290, 80, 80, 30);
    button_colour_bg_svg_4->setBounds(210, 110, 190, 30);
    button_colour_bg_svg_5->setBounds(250, 80, 40, 30);
    button_colour_bg_svg_6->setBounds(370, 80, 30, 30);
    button_colour_bg_svg_7->setBounds(210, 50, 40, 30);
    copy->setBounds(870, 135, 50, 30);
    past->setBounds(920, 135, 50, 30);
    button_colour_buttons_off->setBounds(610, 100, 30, 30);
    button_colour_buttons_font_off->setBounds(640, 100, 30, 30);
    button_colour_slider_bg->setBounds(680, 70, 30, 30);
    button_remove_preset->setBounds(1020, 135, 85, 30);
    label_11->setBounds(450, 135, 80, 30);
    toggle_for_all->setBounds(540, 135, 33, 33);
    copy2->setBounds(610, 135, 50, 30);
    past2->setBounds(660, 135, 50, 30);
    button_colour_slider_disabled->setBounds(650, 70, 30, 30);
    label_section->setBounds(180, 0, 250, 30);
    label_colour->setBounds(440, 0, 290, 30);
    colour_selector->setBounds(760, 40, 210, 90);
    label_colour2->setBounds(740, 0, 250, 30);
    label_section2->setBounds(1000, 0, 125, 30);
    combo_theme->setBounds(1020, 40, 85, 30);
    label->setBounds(760, 135, 110, 30);
    button_colour_oszi_1->setBounds(620, 40, 30, 30);
    button_colour_oszi_2->setBounds(650, 40, 30, 30);
    button_colour_oszi_3->setBounds(680, 40, 30, 30);
    selected_section_marker->setBounds(470, 220, 6, 6);
    selected_element_marker->setBounds(210, 230, 6, 6);
    credits_poper->setBounds(1130, 50, 320, 160);
    close->setBounds(1420, 5, 25, 25);
#include "mono_ui_includeHacks_END.h"

    open_colour_selector(current_colour);
}

void Monique_Ui_GlobalSettings::comboBoxChanged(juce::ComboBox *comboBoxThatHasChanged)
{
    if (comboBoxThatHasChanged == combo_theme.get())
    {
        juce::String new_name = combo_theme->getText();
        juce::String old_name = combo_theme->getItemText(combo_theme->getSelectedItemIndex());
        if (old_name != new_name && combo_theme->getSelectedItemIndex() == -1)
        {
            synth_data->create_new_theme(new_name);
            // show_programs_and_select(true);
        }
        else
        {
#ifdef ASK_FOR_SAVE
            synth_data->ask_and_save_if_changed();
#endif
            block_colour_update = true;
            if (synth_data->load_theme(combo_theme->getText()))
            {
                colour_selector->setCurrentColour(*current_edited_colour);
            }
            get_editor()->repaint();
            block_colour_update = false;
        }
        update_colour_presets();
    }
}

void Monique_Ui_GlobalSettings::buttonClicked(juce::Button *buttonThatWasClicked)
{
    if (buttonThatWasClicked == button_colour_bg.get())
    {
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(BG_THEME);
        label_section->setText("ELEMENT: Background", juce::dontSendNotification);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_background.get())
    {
        open_colour_selector(COLOUR_CODES::AREA_COLOUR);
        label_colour->setText("ELEMENT: Section Background", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == toggle_animate_input_env.get())
    {
        synth_data->animate_envs = buttonThatWasClicked->getToggleState();
    }
    else if (buttonThatWasClicked == toggle_show_tooltips.get())
    {
        synth_data->show_tooltips = buttonThatWasClicked->getToggleState();
        get_editor()->update_tooltip_handling(false);
    }
    else if (buttonThatWasClicked == button_colour_buttons_on.get())
    {
        open_colour_selector(COLOUR_CODES::BUTTON_ON_COLOUR);
        label_colour->setText("ELEMENT: Button On", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_slider_1.get())
    {
        open_colour_selector(COLOUR_CODES::VALUE_SLIDER_COLOUR);
        label_colour->setText("ELEMENT: Front Slider", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_slider_2.get())
    {
        open_colour_selector(COLOUR_CODES::VALUE_SLIDER_2_COLOUR);
        label_colour->setText("ELEMENT: Back Slider", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_slider_mod.get())
    {
        open_colour_selector(COLOUR_CODES::MOD_SLIDER_COLOUR);
        label_colour->setText("ELEMENT: Modulation Slider (back)", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_buttons_font_on.get())
    {
        open_colour_selector(COLOUR_CODES::BUTTON_ON_FONT_COLOUR);
        label_colour->setText("ELEMENT: Button Font ON", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_labels.get())
    {
        open_colour_selector(COLOUR_CODES::AREA_FONT_COLOUR);
        label_colour->setText("ELEMENT: Section Labels", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_replace_preset.get())
    {
        synth_data->replace_theme(combo_theme->getText());
    }
    else if (buttonThatWasClicked == button_save_as_preset.get())
    {
        combo_theme->setEditableText(true);
        combo_theme->showEditor();
    }
    else if (buttonThatWasClicked == toggle_animate_sliders.get())
    {
        synth_data->animate_sliders = buttonThatWasClicked->getToggleState();
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_1.get())
    {
        label_section->setText("SECTION: Filters", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(FILTER_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_2.get())
    {
        label_section->setText("SECTION: FM", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(FM_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_3.get())
    {
        label_section->setText("SECTION: FX/EQ / AMP", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(FX_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_4.get())
    {
        label_section->setText("SECTION: Arpeggiator", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(ARP_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_5.get())
    {
        label_section->setText("SECTION: Morph", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(MORPH_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_6.get())
    {
        label_section->setText("SECTION:: MAster Out", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(MASTER_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == button_colour_bg_svg_7.get())
    {
        label_section->setText("SECTION: Oscillators", juce::dontSendNotification);
        editable_theme = &ui_refresher->look_and_feel->colours.get_theme(OSC_THEME);
        open_colour_selector(current_colour);
        force_repaint = true;
    }
    else if (buttonThatWasClicked == copy.get())
    {
        colour_clipboard = last_repainted_colour.getARGB();
    }
    else if (buttonThatWasClicked == past.get())
    {
        colour_selector->setCurrentColour(juce::Colour(colour_clipboard));
    }
    else if (buttonThatWasClicked == button_colour_buttons_off.get())
    {
        open_colour_selector(COLOUR_CODES::BUTTON_OFF_COLOUR);
        label_colour->setText("ELEMENT: Button OFF", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_buttons_font_off.get())
    {
        open_colour_selector(COLOUR_CODES::BUTTON_OFF_FONT_COLOUR);
        label_colour->setText("ELEMENT: Button Font OFF", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_slider_bg.get())
    {
        open_colour_selector(COLOUR_CODES::SLIDER_BACKGROUND_COLOUR);
        label_colour->setText("ELEMENT: Slider BG", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_remove_preset.get())
    {
        if (synth_data->remove_theme(combo_theme->getText()))
        {
            update_colour_presets();
        }
    }
    else if (buttonThatWasClicked == toggle_for_all.get())
    {
    }
    else if (buttonThatWasClicked == copy2.get())
    {
        if (!look_and_feel->colours.theme_clipboard)
        {
            look_and_feel->colours.theme_clipboard =
                std::make_unique<SectionTheme>(CLIPBOARD_THEME);
        }
        if (editable_theme)
        {
            look_and_feel->colours.theme_clipboard->copy(*editable_theme);
        }
    }
    else if (buttonThatWasClicked == past2.get())
    {
        if (look_and_feel->colours.theme_clipboard)
        {
            block_colour_update = true;
            editable_theme->copy(*look_and_feel->colours.theme_clipboard);
            colour_selector->setCurrentColour(*current_edited_colour);
            get_editor()->repaint();
            block_colour_update = false;
        }
    }
    else if (buttonThatWasClicked == button_colour_slider_disabled.get())
    {
        open_colour_selector(COLOUR_CODES::DISABLED_SLIDER_COLOUR);
        label_colour->setText("ELEMENT: Slider Disabled", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_oszi_1.get())
    {
        open_colour_selector(COLOUR_CODES::OSZI_1);
        label_colour->setText("ELEMENT: Oszi 1", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_oszi_2.get())
    {
        open_colour_selector(COLOUR_CODES::OSZI_2);
        label_colour->setText("ELEMENT: Oszi 2", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == button_colour_oszi_3.get())
    {
        open_colour_selector(COLOUR_CODES::OSZI_3);
        label_colour->setText("ELEMENT: Oszi 3", juce::dontSendNotification);
    }
    else if (buttonThatWasClicked == selected_section_marker.get())
    {
    }
    else if (buttonThatWasClicked == selected_element_marker.get())
    {
    }
    else if (buttonThatWasClicked == close.get())
    {
        parent->editor_global_settings = nullptr;
        return;
    }
}

void Monique_Ui_GlobalSettings::labelTextChanged(juce::Label *labelThatHasChanged)
{
    if (labelThatHasChanged == label.get())
    {
        colour_selector->setCurrentColour(juce::Colour::fromString(label->getText()));
    }
}

