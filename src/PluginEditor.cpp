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

#include "PluginEditor.h"
#include "BinaryData.h"
#include "Params.h"
#include <algorithm>
#include <cmath>

Cell::Cell (const juce::String& cellName)
{
    name.setText (cellName, juce::dontSendNotification);
    name.setJustificationType (juce::Justification::centred);
    name.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (name);
}

void Cell::resized()
{
    auto r = getLocalBounds();
    name.setBounds (r.removeFromBottom (18));
    contentArea = r;
    layoutContent();
}

void Cell::setHintActive (bool active)
{
    auto tip = active ? hint : juce::String();
    setTooltip (tip);
    applyTooltip (tip);
}

Knob::Knob (juce::AudioProcessorValueTreeState& state, const juce::String& id,
            const juce::String& label, const juce::String& suffix, juce::Colour accent,
            int decimals)
    : Cell (label)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    slider.textFromValueFunction = [suffix, decimals] (double value)
    {
        auto text = decimals > 0 ? juce::String (value, decimals)
                                 : juce::String (juce::roundToInt (value));
        return suffix.isEmpty() ? text : text + suffix;
    };
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
    if (auto* parameter = state.getParameter (id))
        slider.setDoubleClickReturnValue (
            true, parameter->getNormalisableRange().convertFrom0to1 (parameter->getDefaultValue()));
    slider.updateText();
}

LabeledCombo::LabeledCombo (juce::AudioProcessorValueTreeState& state, const juce::String& id,
                            const juce::String& label)
    : Cell (label)
{
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (state.getParameter (id)))
        box.addItemList (choice->choices, 1);
    box.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (box);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, box);
}

Panel::Panel (const juce::String& panelTitle, juce::Colour panelAccent)
    : title (panelTitle), accent (panelAccent)
{
}

void Panel::addCell (juce::Component& c)
{
    cells.push_back (&c);
    addAndMakeVisible (c);
}

void Panel::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (Colors::panel.withAlpha (0.98f));
    g.fillRoundedRectangle (bounds, 12.0f);
    g.setColour (Colors::panelOutline);
    g.drawRoundedRectangle (bounds, 12.0f, 1.0f);
    auto line = getLocalBounds().reduced (12, 0).removeFromTop (34).toFloat();
    g.setColour (accent.withAlpha (0.8f));
    g.drawLine (line.getX(), line.getBottom() - 2.0f, line.getRight(), line.getBottom() - 2.0f, 1.2f);
    g.setColour (accent);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (title.toUpperCase(), getLocalBounds().reduced (16, 0).removeFromTop (30),
                juce::Justification::centredLeft, false);
}

void Panel::resized()
{
    if (cells.empty())
        return;
    auto area = getLocalBounds().reduced (8, 5);
    area.removeFromTop (30);
    const auto cellWidth = area.getWidth() / int (cells.size());
    for (auto* cell : cells)
        cell->setBounds (area.removeFromLeft (cellWidth).reduced (1, 0));
}

LiveCutEditor::LiveCutEditor (LiveCutAudioProcessor& p)
    : AudioProcessorEditor (p),
      processor (p),
      subdiv (p.apvts, ParamIDs::subdiv, "Slices"),
      seed (p.apvts, ParamIDs::seed, "Seed", "", Colors::accent),
      minPhrase (p.apvts, ParamIDs::minphrase, "Min Phrase", "", Colors::accent),
      maxPhrase (p.apvts, ParamIDs::maxphrase, "Max Phrase", "", Colors::accent),
      duty (p.apvts, ParamIDs::duty, "Duty", "%", Colors::accent),
      fade (p.apvts, ParamIDs::fade, "Fade", " ms", Colors::accentProc, 1),
      fillDuty (p.apvts, ParamIDs::fillduty, "Fill", "%", Colors::accentProc),
      minAmp (p.apvts, ParamIDs::minamp, "Min Amp", "%", Colors::accentProc),
      maxAmp (p.apvts, ParamIDs::maxamp, "Max Amp", "%", Colors::accentProc),
      straight (p.apvts, ParamIDs::straight, "Straight", "%", Colors::accentProc),
      regular (p.apvts, ParamIDs::regular, "Regular", "%", Colors::accentProc),
      ritard (p.apvts, ParamIDs::ritard, "Ritard", "%", Colors::accentProc),
      speed (p.apvts, ParamIDs::speed, "Speed", "", Colors::accentProc, 3),
      minPan (p.apvts, ParamIDs::minpan, "Min Pan", "%", Colors::accentFx),
      maxPan (p.apvts, ParamIDs::maxpan, "Max Pan", "%", Colors::accentFx),
      minPitch (p.apvts, ParamIDs::minpitch, "Min Pitch", " ct", Colors::accentFx),
      maxPitch (p.apvts, ParamIDs::maxpitch, "Max Pitch", " ct", Colors::accentFx)
{
    setLookAndFeel (&lookAndFeel);
    portraitImage = juce::ImageFileFormat::loadFrom (BinaryData::pimpmycutportrait_jpg,
                                                       BinaryData::pimpmycutportrait_jpgSize);

    bypassButton.setClickingTogglesState (true);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.apvts, ParamIDs::bypass, bypassButton);
    bypassButton.setTooltip ("Pass the input through without slicing.");

    helpButton.setTooltip ("Turn on help, then hover over any control.");
    helpButton.setClickingTogglesState (true);
    helpButton.onClick = [this] { applyHints(); };
    aboutButton.setTooltip ("About Pimp my Cut");
    aboutButton.onClick = [this] { aboutOverlay.show(); };
    addAndMakeVisible (bypassButton);
    addAndMakeVisible (helpButton);
    addAndMakeVisible (aboutButton);

    groovePanel.addCell (subdiv);
    groovePanel.addCell (seed);
    addAndMakeVisible (groovePanel);

    for (auto* cell : {&minPhrase, &maxPhrase, &duty})
        playbackPanel.addCell (*cell);
    addAndMakeVisible (playbackPanel);

    for (auto* cell : {&fade, &fillDuty, &minAmp, &maxAmp})
        envelopePanel.addCell (*cell);
    addAndMakeVisible (envelopePanel);

    for (auto* cell : {&straight, &regular, &ritard, &speed})
        warpPanel.addCell (*cell);
    addAndMakeVisible (warpPanel);

    for (auto* cell : {&minPan, &maxPan, &minPitch, &maxPitch})
        outputPanel.addCell (*cell);
    addAndMakeVisible (outputPanel);

    addChildComponent (aboutOverlay);

    setHints();
    setResizable (true, true);
    setResizeLimits (1200, 800, 1920, 1280);
    setSize (1440, 960);
    startTimerHz (30);
}

LiveCutEditor::~LiveCutEditor()
{
    setLookAndFeel (nullptr);
}

#if JUCE_MAC
namespace
{
    void repaintEditorSafely (juce::Component& component)
    {
        component.resized();
        component.repaint();
        if (auto* peer = component.getPeer())
            peer->repaint (component.getLocalBounds());
    }
}
#endif

void LiveCutEditor::visibilityChanged()
{
#if JUCE_MAC
    if (isVisible())
        juce::Timer::callAfterDelay (30, [safe = juce::Component::SafePointer<LiveCutEditor> (this)]
        {
            if (safe != nullptr)
                repaintEditorSafely (*safe);
        });
#endif
}

void LiveCutEditor::parentHierarchyChanged()
{
#if JUCE_MAC
    if (isShowing())
        repaintEditorSafely (*this);
#endif
}

void LiveCutEditor::paint (juce::Graphics& g)
{
    g.fillAll (Colors::background);

    juce::ColourGradient glow (Colors::accent.withAlpha (0.11f), float (getWidth()) * 0.5f, 0.0f,
                               juce::Colours::transparentBlack, float (getWidth()) * 0.5f,
                               float (getHeight()) * 0.62f, false);
    g.setGradientFill (glow);
    g.fillRect (getLocalBounds());

    if (portraitImage.isValid() && !portraitArea.isEmpty())
    {
        const auto domeBounds = portraitArea.toFloat();
        juce::Path dome;
        dome.startNewSubPath (domeBounds.getX(), domeBounds.getBottom());
        dome.cubicTo (domeBounds.getX(), domeBounds.getY() + domeBounds.getHeight() * 0.32f,
                      domeBounds.getX() + domeBounds.getWidth() * 0.15f, domeBounds.getY(),
                      domeBounds.getCentreX(), domeBounds.getY());
        dome.cubicTo (domeBounds.getX() + domeBounds.getWidth() * 0.85f, domeBounds.getY(),
                      domeBounds.getRight(), domeBounds.getY() + domeBounds.getHeight() * 0.32f,
                      domeBounds.getRight(), domeBounds.getBottom());
        dome.closeSubPath();
        g.setColour (Colors::panel);
        g.fillPath (dome);
        g.saveState();
        g.reduceClipRegion (dome);
        g.drawImage (portraitImage, domeBounds, juce::RectanglePlacement::fillDestination);
        g.restoreState();
        juce::ColourGradient rim (Colors::accent, domeBounds.getX(), domeBounds.getY(),
                                  Colors::accentFx, domeBounds.getRight(), domeBounds.getY(), false);
        rim.addColour (0.5, Colors::accentProc);
        g.setGradientFill (rim);
        g.strokePath (dome, juce::PathStrokeType (3.0f));
    }

    if (!bodyArea.isEmpty())
    {
        auto body = bodyArea.toFloat();
        g.setColour (Colors::panel.withAlpha (0.96f));
        g.fillRoundedRectangle (body, 24.0f);
        juce::ColourGradient frameGlow (Colors::accent.withAlpha (0.95f), body.getX(), body.getY(),
                                        Colors::accentFx.withAlpha (0.95f), body.getRight(), body.getY(), false);
        frameGlow.addColour (0.5, Colors::accentProc);
        g.setGradientFill (frameGlow);
        g.drawRoundedRectangle (body, 24.0f, 3.0f);
        g.setColour (Colors::accentProc.withAlpha (0.28f));
        g.drawRoundedRectangle (body.reduced (7.0f), 18.0f, 1.0f);
    }

    auto titleBounds = titleArea;
    g.setColour (Colors::accent);
    g.setFont (juce::Font (juce::FontOptions (37.0f, juce::Font::bold | juce::Font::italic)));
    g.drawFittedText ("Pimp my Cut", titleBounds.removeFromTop (43),
                      juce::Justification::centred, 1);
    g.setColour (Colors::text);
    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.drawText ("B E A T   S L I C E R", titleBounds,
                juce::Justification::centred, false);

    if (!railArea.isEmpty())
    {
        auto rail = railArea;
        const juce::String labels[] {"WARP", "GROOVE", "SYNC", "LIVE"};
        const juce::Colour accents[] {Colors::accentProc, Colors::accent, Colors::accentFx, Colors::led};
        const int gap = 6;
        const int height = (rail.getHeight() - gap * 3) / 4;
        for (int i = 0; i < 4; ++i)
        {
            auto button = rail.removeFromTop (height);
            rail.removeFromTop (gap);
            g.setColour (i == 0 ? accents[i].withAlpha (0.28f) : Colors::panel.withAlpha (0.95f));
            g.fillRoundedRectangle (button.toFloat(), 9.0f);
            g.setColour (accents[i].withAlpha (i == 0 ? 1.0f : 0.55f));
            g.drawRoundedRectangle (button.toFloat().reduced (0.5f), 9.0f, i == 0 ? 1.8f : 1.0f);
            g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
            g.drawText (labels[i], button, juce::Justification::centred, false);
        }
    }

    if (!waveformArea.isEmpty())
    {
        auto wave = waveformArea.toFloat();
        g.setColour (juce::Colour (0xff08050d));
        g.fillRoundedRectangle (wave, 10.0f);
        g.setColour (Colors::panelOutline);
        g.drawRoundedRectangle (wave, 10.0f, 1.0f);

        const auto left = wave.getX() + 6.0f;
        const auto right = wave.getRight() - 6.0f;
        const auto top = wave.getY() + 22.0f;
        const auto bottom = wave.getBottom() - 6.0f;
        const auto centreY = (top + bottom) * 0.5f;
        const auto sliceWidth = (right - left) / 16.0f;
        const auto activeSlice = int (processor.getKernel().getCutCount() % 16);

        for (int slice = 0; slice < 16; ++slice)
        {
            auto x = left + sliceWidth * float (slice);
            if (slice == activeSlice)
            {
                g.setColour (Colors::accent.withAlpha (0.11f));
                g.fillRect (juce::Rectangle<float> (x + 1.0f, top - 18.0f, sliceWidth - 2.0f, bottom - top + 18.0f));
            }
            g.setColour (Colors::accentProc.withAlpha (slice % 4 == 0 ? 0.75f : 0.35f));
            g.drawVerticalLine (int (x), top - 1.0f, bottom);
            g.setColour (slice == activeSlice ? Colors::accent : Colors::text);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (juce::String (slice + 1),
                        juce::Rectangle<int> (int (x), int (wave.getY() + 2.0f),
                                              int (sliceWidth), 17),
                        juce::Justification::centred, false);
        }

        g.setColour (Colors::textDim.withAlpha (0.45f));
        g.drawHorizontalLine (int (centreY), left, right);

        const auto stepX = (right - left) / float (waveform.size());
        for (size_t i = 0; i < waveform.size(); ++i)
        {
            const auto amp = juce::jlimit (0.015f, 1.0f, std::abs (waveform[i]));
            const auto barHeight = juce::jmax (1.2f, amp * (bottom - top) * 0.44f);
            const auto x = left + float (i) * stepX;
            const auto section = float (i) / float (waveform.size());
            auto colour = section < 0.42f
                              ? Colors::accent.interpolatedWith (Colors::accentProc, section / 0.42f)
                              : Colors::accentProc.interpolatedWith (Colors::accentFx,
                                  (section - 0.42f) / 0.58f);
            g.setColour (colour.withAlpha (juce::jlimit (0.35f, 0.95f, amp + 0.2f)));
            g.fillRoundedRectangle (juce::Rectangle<float> (x, centreY - barHeight,
                                                             juce::jmax (1.0f, stepX - 1.0f),
                                                             barHeight * 2.0f), 1.2f);
        }
    }

    if (!infoArea.isEmpty())
    {
        auto info = infoArea.toFloat();
        g.setColour (Colors::panel.withAlpha (0.8f));
        g.fillRoundedRectangle (info, 10.0f);
        g.setColour (Colors::panelOutline);
        g.drawRoundedRectangle (info, 10.0f, 1.0f);
        auto content = info.reduced (10.0f);
        g.setColour (Colors::accentProc);
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText ("WARP MODE", content.removeFromTop (22).toNearestInt(),
                    juce::Justification::centred, false);
        g.setColour (hostPlaying ? Colors::led : Colors::textDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f)));
        g.drawText (hostPlaying ? "DAW PLAYING" : "WAITING FOR AUDIO",
                    content.removeFromTop (24).toNearestInt(), juce::Justification::centred, true);
        g.setColour (Colors::text);
        g.setFont (juce::Font (juce::FontOptions (21.0f, juce::Font::bold)));
        g.drawText (juce::String (displayedTempo, 1) + " BPM",
                    content.removeFromTop (32).toNearestInt(), juce::Justification::centred, false);
        g.setColour (Colors::textDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.drawText ("TEMPO SYNC", content.removeFromTop (18).toNearestInt(),
                    juce::Justification::centred, false);

        auto meter = content.reduced (8.0f, 6.0f);
        const auto meterWidth = juce::jmax (3.0f, (meter.getWidth() - 5.0f) * 0.5f);
        for (int channel = 0; channel < 2; ++channel)
        {
            auto x = meter.getX() + float (channel) * (meterWidth + 5.0f);
            for (int bar = 0; bar < 12; ++bar)
            {
                auto y = meter.getBottom() - float (bar + 1) * (meter.getHeight() / 12.0f);
                auto color = bar < 7 ? Colors::accent : (bar < 10 ? Colors::led : Colors::accentProc);
                g.setColour (color.withAlpha (hostPlaying ? 0.92f : 0.28f));
                g.fillRoundedRectangle (juce::Rectangle<float> (x, y, meterWidth - 1.0f,
                                                                 juce::jmax (2.0f, meter.getHeight() / 12.0f - 1.0f)),
                                        1.0f);
            }
        }
    }

    if (!stepsArea.isEmpty())
    {
        auto r = stepsArea.toFloat();
        const auto activeSlice = int (processor.getKernel().getCutCount() % 16);
        const auto transportWidth = 70.0f;
        g.setColour (hostPlaying ? Colors::accent.withAlpha (0.24f) : Colors::panel);
        g.fillRoundedRectangle (juce::Rectangle<float> (r.getX(), r.getY(), transportWidth, r.getHeight()), 8.0f);
        g.setColour (hostPlaying ? Colors::accent : Colors::panelOutline);
        g.drawRoundedRectangle (juce::Rectangle<float> (r.getX(), r.getY(), transportWidth, r.getHeight()), 8.0f, 1.5f);
        juce::Path transportIcon;
        if (hostPlaying)
        {
            transportIcon.addRectangle (r.getX() + 28.0f, r.getCentreY() - 9.0f, 5.0f, 18.0f);
            transportIcon.addRectangle (r.getX() + 39.0f, r.getCentreY() - 9.0f, 5.0f, 18.0f);
        }
        else
        {
            transportIcon.addTriangle (r.getX() + 26.0f, r.getCentreY() - 11.0f,
                                       r.getX() + 26.0f, r.getCentreY() + 11.0f,
                                       r.getX() + 45.0f, r.getCentreY());
        }
        g.setColour (Colors::led);
        g.fillPath (transportIcon);

        auto cells = r.withTrimmedLeft (transportWidth + 10.0f);
        const auto gap = 5.0f;
        const auto cellWidth = (cells.getWidth() - 15.0f * gap) / 16.0f;
        for (int i = 0; i < 16; ++i)
        {
            auto cell = juce::Rectangle<float> (cells.getX() + float (i) * (cellWidth + gap),
                                                 cells.getY(), cellWidth, cells.getHeight());
            auto active = i == activeSlice;
            g.setColour (active ? Colors::accent.withAlpha (0.22f) : Colors::panel);
            g.fillRoundedRectangle (cell, 7.0f);
            g.setColour (active ? Colors::accent : Colors::panelOutline);
            g.drawRoundedRectangle (cell, 7.0f, active ? 1.8f : 1.0f);
            g.setColour (active ? Colors::text : Colors::textDim);
            g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
            g.drawText (juce::String (i + 1), cell.toNearestInt(), juce::Justification::centred, false);
        }
    }

    auto frame = getLocalBounds().toFloat().reduced (4.0f);
    juce::ColourGradient neon (Colors::accent, frame.getX(), frame.getY(),
                               Colors::accentFx, frame.getRight(), frame.getY(), false);
    neon.addColour (0.48, Colors::accentProc);
    g.setGradientFill (neon);
    g.drawRoundedRectangle (frame, 14.0f, 1.4f);
}

void LiveCutEditor::resized()
{
    aboutOverlay.setBounds (getLocalBounds());

    const auto width = getWidth();
    const auto height = getHeight();
    const int bodyTop = juce::roundToInt (float (height) * 0.385f);
    bodyArea = {16, bodyTop, width - 32, height - bodyTop - 14};
    portraitArea = {width / 2 - juce::jmin (width / 2 - 30, 365),
                    0,
                    juce::jmin (width - 60, 730),
                    bodyTop + 28};

    auto inner = bodyArea.reduced (14, 12);
    const auto headerHeight = juce::jlimit (48, 64, bodyArea.getHeight() / 9);
    auto header = inner.removeFromTop (headerHeight);
    titleArea = header.withSizeKeepingCentre (juce::jmin (390, header.getWidth() / 3), header.getHeight());
    aboutButton.setBounds (header.removeFromRight (38).withSizeKeepingCentre (34, 34));
    header.removeFromRight (5);
    helpButton.setBounds (header.removeFromRight (38).withSizeKeepingCentre (34, 34));
    header.removeFromRight (7);
    bypassButton.setBounds (header.removeFromRight (94).withSizeKeepingCentre (88, 34));

    inner.removeFromTop (7);
    const auto waveHeight = juce::jlimit (136, 190, juce::roundToInt (float (bodyArea.getHeight()) * 0.33f));
    auto visualRow = inner.removeFromTop (waveHeight);
    railArea = visualRow.removeFromLeft (116);
    visualRow.removeFromLeft (8);
    infoArea = visualRow.removeFromRight (176);
    visualRow.removeFromRight (8);
    waveformArea = visualRow;

    inner.removeFromTop (8);
    stepsArea = inner.removeFromTop (juce::jlimit (46, 62, bodyArea.getHeight() / 10));
    inner.removeFromTop (8);

    auto panels = inner;
    const int gap = 8;
    const int usable = panels.getWidth() - gap * 4;
    const std::array<float, 5> weights {0.18f, 0.20f, 0.22f, 0.23f, 0.17f};
    juce::Component* panelList[] = {&groovePanel, &playbackPanel, &envelopePanel, &warpPanel, &outputPanel};
    for (int i = 0; i < 5; ++i)
    {
        auto panelWidth = i == 4 ? panels.getWidth() : juce::roundToInt (float (usable) * weights[size_t (i)]);
        panelList[i]->setBounds (panels.removeFromLeft (panelWidth));
        if (i < 4)
            panels.removeFromLeft (gap);
    }
}

void LiveCutEditor::setHints()
{
    auto add = [this] (Cell& cell, const juce::String& text)
    {
        cell.setHint (text);
        hintedCells.push_back (&cell);
    };
    add (subdiv, "Number of rhythmic subdivisions per bar. This is the grid used for Warp cuts.");
    add (seed, "Random seed. Change it to generate a different repeat pattern.");
    add (minPhrase, "Shortest phrase length in bars before a new Warp pattern is chosen.");
    add (maxPhrase, "Longest phrase length in bars before a new Warp pattern is chosen.");
    add (duty, "Length of each repeat as a percentage of its slot.");
    add (fade, "Fade applied at cut boundaries, in milliseconds.");
    add (fillDuty, "Playback amount used during fill sections.");
    add (minAmp, "Lower bound for random level changes per cut.");
    add (maxAmp, "Upper bound for random level changes per cut.");
    add (straight, "Chance of playing a block straight through.");
    add (regular, "Chance of evenly spaced repeat patterns.");
    add (ritard, "Chance that a Warp pattern slows down.");
    add (speed, "Acceleration factor for Warp repeats.");
    add (minPan, "Lower bound for the random stereo position of a cut.");
    add (maxPan, "Upper bound for the random stereo position of a cut.");
    add (minPitch, "Lower bound for random pitch shift, in cents.");
    add (maxPitch, "Upper bound for random pitch shift, in cents.");
}

void LiveCutEditor::applyHints()
{
    const bool enabled = helpButton.getToggleState();
    for (auto* cell : hintedCells)
        cell->setHintActive (enabled);
    bypassButton.setTooltip (enabled ? "Pass the input through without slicing." : "");
}

void LiveCutEditor::timerCallback()
{
    processor.copyWaveform (waveform);
    displayedTempo = processor.getCurrentTempo();
    hostPlaying = processor.isHostPlaying();

    lastCutCount = processor.getKernel().getCutCount();
    repaint();
}
