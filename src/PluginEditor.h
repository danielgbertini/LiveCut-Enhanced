/*
 This file is part of LiveCut Enhanced.
 Based on Livecut, Copyright 2004 by Remy Muller.

 Livecut can be redistributed and/or modified under the terms of the
 GNU General Public License, as published by the Free Software Foundation;
 either version 2 of the License, or (at your option) any later version.

 Livecut is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.
 */

#pragma once

#include "PluginProcessor.h"
#include "ui/AboutOverlay.h"
#include "ui/LiveCutLookAndFeel.h"

#include <array>
#include <vector>

class Cell : public juce::Component
{
public:
    explicit Cell (const juce::String& cellName);
    void resized() override;
    void setHint (const juce::String& text) { hint = text; }
    void setHintActive (bool active);

protected:
    virtual void layoutContent() = 0;
    virtual void applyTooltip (const juce::String& tooltip) = 0;
    juce::Label name;
    juce::Rectangle<int> contentArea;
    juce::String hint;
};

class Knob : public Cell
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& paramID,
          const juce::String& displayName, const juce::String& suffix,
          juce::Colour accent, int numDecimals = 0);
    juce::Slider slider;
private:
    void layoutContent() override { slider.setBounds (contentArea); }
    void applyTooltip (const juce::String& tip) override { slider.setTooltip (tip); }
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class LabeledCombo : public Cell
{
public:
    LabeledCombo (juce::AudioProcessorValueTreeState&, const juce::String& paramID,
                  const juce::String& displayName);
    juce::ComboBox box;
private:
    void layoutContent() override
    {
        box.setBounds (contentArea.withSizeKeepingCentre (juce::jmin (contentArea.getWidth(), 108), 28));
    }
    void applyTooltip (const juce::String& tip) override { box.setTooltip (tip); }
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
};

class Panel : public juce::Component
{
public:
    Panel (const juce::String& title, juce::Colour accent);
    void addCell (juce::Component&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    juce::String title;
    juce::Colour accent;
    std::vector<juce::Component*> cells;
};

class LiveCutEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LiveCutEditor (LiveCutAudioProcessor&);
    ~LiveCutEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void visibilityChanged() override;
    void parentHierarchyChanged() override;

private:
    void timerCallback() override;
    void setHints();
    void applyHints();

    LiveCutAudioProcessor& processor;
    LiveCutLookAndFeel lookAndFeel;
    juce::TooltipWindow tooltipWindow {this, 250};
    juce::TextButton bypassButton {"BYPASS"};
    juce::TextButton helpButton {"?"};
    juce::TextButton aboutButton {"•••"};
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    std::vector<Cell*> hintedCells;
    juce::Rectangle<int> bodyArea, portraitArea, titleArea, waveformArea, stepsArea, infoArea, railArea;
    juce::Image portraitImage;
    std::array<float, LiveCutAudioProcessor::waveformSize> waveform {};
    juce::uint32 lastCutCount = 0;
    bool hostPlaying = false;
    double displayedTempo = 120.0;

    Panel groovePanel {"Groove", Colors::accent};
    LabeledCombo subdiv;
    Knob seed;

    Panel playbackPanel {"Playback", Colors::accent};
    Knob minPhrase, maxPhrase, duty;

    Panel envelopePanel {"Envelope", Colors::accentProc};
    Knob fade, fillDuty, minAmp, maxAmp;

    Panel warpPanel {"Warp", Colors::accentProc};
    Knob straight, regular, ritard, speed;

    Panel outputPanel {"Output", Colors::accentFx};
    Knob minPan, maxPan, minPitch, maxPitch;

    AboutOverlay aboutOverlay;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LiveCutEditor)
};
