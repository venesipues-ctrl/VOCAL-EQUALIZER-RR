#include "PluginEditor.h"

namespace
{
    const juce::Colour bg (0xff0b121a), panel (0xff26313b), screen (0xff07222e),
                       cyan (0xff19d9f0), amber (0xfff5b82e), text (0xffe8f1f5), grid (0x3348a9c0);

    juce::Font bold (float h) { return juce::Font (juce::FontOptions (h, juce::Font::bold)); }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
    {
        auto f = r.toFloat();
        g.setGradientFill (juce::ColourGradient (panel.brighter (0.12f), 0, f.getY(),
                                                 panel.darker (0.45f), 0, f.getBottom(), false));
        g.fillRoundedRectangle (f, 8.0f);
        g.setColour (juce::Colour (0xff5b6b78));
        g.drawRoundedRectangle (f.reduced (1.0f), 8.0f, 1.5f);
        g.setColour (text);
        g.setFont (bold (19.0f));
        g.drawText (title, r.removeFromTop (34), juce::Justification::centred);
    }
}

RRLookAndFeel::RRLookAndFeel()
{
    setColour (juce::TextButton::textColourOffId, text);
    setColour (juce::TextButton::textColourOnId, juce::Colours::black);
    setColour (juce::ComboBox::backgroundColourId, bg);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff5b6b78));
    setColour (juce::PopupMenu::backgroundColourId, bg);
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void RRLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float start, float end, juce::Slider&)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = start + pos * (end - start);

    juce::Path arc;
    arc.addCentredArc (c.x, c.y, radius, radius, 0.0f, start, angle, true);
    g.setColour (cyan);
    g.strokePath (arc, juce::PathStrokeType (3.0f));

    const auto cap = juce::Rectangle<float> (radius * 1.6f, radius * 1.6f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, cap.getX(), cap.getY(),
                                             juce::Colour (0xff59636b), cap.getRight(), cap.getBottom(), false));
    g.fillEllipse (cap);
    g.setColour (juce::Colours::black);
    g.drawEllipse (cap, 2.0f);
    g.drawLine ({ c.getPointOnCircumference (radius * 0.3f, angle),
                  c.getPointOnCircumference (radius * 0.75f, angle) }, 3.5f);
}

void RRLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                          bool over, bool down)
{
    const bool isBypass = b.getButtonText() == "BYPASS";
    auto colour = b.getToggleState() ? (isBypass ? amber : cyan) : juce::Colour (0xff17222c);
    if (over || down) colour = colour.brighter (0.15f);
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (colour);
    g.fillRoundedRectangle (r, 5.0f);
    g.setColour (juce::Colour (0xff5b6b78));
    g.drawRoundedRectangle (r, 5.0f, 1.2f);
}

Canvas::Canvas (VocalEqProcessor& p)
    : proc (p),
      inAtt (p.apvts, "inputGain", inKnob), outAtt (p.apvts, "outputGain", outKnob),
      bypassTopAtt (p.apvts, "bypass", bypassTop), bypassSideAtt (p.apvts, "bypass", bypassSide)
{
    for (auto* k : { &inKnob, &outKnob })
    {
        k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 20);
        k->setTextValueSuffix (" dB");
        k->setDoubleClickReturnValue (true, 0.0);
        addAndMakeVisible (k);
    }

    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter ("channelMode")))
        channelBox.addItemList (choice->choices, 1);
    channelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "channelMode", channelBox);
    addAndMakeVisible (channelBox);

    for (auto* b : { &bypassTop, &bypassSide, &compactButton, &expandButton })
        addAndMakeVisible (b);
    bypassTop.setClickingTogglesState (true);
    bypassSide.setClickingTogglesState (true);
    compactButton.setClickingTogglesState (true);
    expandButton.setClickingTogglesState (true);
    compactButton.onClick = [this] { compact = compactButton.getToggleState(); if (onViewChanged) onViewChanged(); };
    expandButton.onClick  = [this] { expanded = expandButton.getToggleState(); if (onViewChanged) onViewChanged(); };

    for (int i = 0; i < 3; ++i)
    {
        addChildComponent (tabs[i]);
        tabs[i].onClick = [this, i] { tab = i; updateTabs(); repaint(); };
    }
    startTimerHz (30);
}

void Canvas::updateTabs()
{
    for (int i = 0; i < 3; ++i)
    {
        tabs[i].setVisible (compact && ! expanded);
        tabs[i].setToggleState (i == tab, juce::dontSendNotification);
    }
}

void Canvas::resized()
{
    compactButton.setToggleState (compact, juce::dontSendNotification);
    expandButton.setToggleState (expanded, juce::dontSendNotification);

    auto r = getLocalBounds().reduced (compact ? 10 : 24);
    header = r.removeFromTop (72);
    r.removeFromTop (8);
    sidePanel = r.removeFromRight (compact ? 240 : 270);
    r.removeFromRight (10);
    moduleArea = expanded ? juce::Rectangle<int>() : r.removeFromBottom (compact ? 230 : 270);
    if (! expanded) r.removeFromBottom (8);
    eqPanel = r;

    auto h = header.reduced (14, 18);
    bypassTop.setBounds (h.removeFromLeft (90));
    h.removeFromLeft (10);
    compactButton.setBounds (h.removeFromLeft (100));
    h.removeFromLeft (10);
    expandButton.setBounds (h.removeFromLeft (110));

    if (compact && ! expanded)
    {
        auto row = moduleArea.removeFromTop (34);
        const int w = row.getWidth() / 3;
        for (auto& t : tabs) t.setBounds (row.removeFromLeft (w).reduced (2));
    }
    updateTabs();

    auto s = sidePanel.reduced (12);
    s.removeFromTop (48);
    auto meters = s.removeFromTop (juce::jmax (180, s.getHeight() - 220));
    const int column = meters.getWidth() / 2;
    for (int i = 0; i < 4; ++i)
        meterArea[i] = { meters.getX() + (i / 2) * column + 25 + (i % 2) * 32, meters.getY(), 24, meters.getHeight() - 8 };

    auto knobs = s.removeFromTop (130);
    knobs.removeFromTop (20);
    inKnob.setBounds (knobs.removeFromLeft (column));
    outKnob.setBounds (knobs);
    s.removeFromTop (10);
    bypassSide.setBounds (s.removeFromTop (34).reduced (50, 0));
    s.removeFromTop (10);
    channelBox.setBounds (s.removeFromTop (30));
    repaint();
}

void Canvas::timerCallback()
{
    for (int i = 0; i < 4; ++i)
    {
        auto& source = i < 2 ? proc.inputPeak[i] : proc.outputPeak[i - 2];
        const float peak = source.exchange (0.0f);
        const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
        level[i] = juce::jmax (db, level[i] - 1.5f);
        if (peak >= 1.0f) clip[i] = true;          // latched until the meter area is reopened
        repaint (meterArea[i]);
    }
}

void Canvas::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float db, bool clipped)
{
    g.setColour (juce::Colours::black);
    g.fillRect (r);
    auto body = r.reduced (3);
    g.setColour (clipped ? juce::Colours::red : juce::Colour (0xff301010));
    g.fillRect (body.removeFromTop (8));
    const int segments = 36;
    const float step = (float) body.getHeight() / segments;
    for (int i = 0; i < segments; ++i)
    {
        const float segmentDb = -48.0f + 48.0f * (float) i / segments;
        const auto colour = segmentDb > -6.0f ? amber : segmentDb > -30.0f ? juce::Colour (0xff35e06a) : cyan;
        g.setColour (db > segmentDb ? colour : colour.withAlpha (0.12f));
        g.fillRect ((float) body.getX(), (float) body.getBottom() - (float) (i + 1) * step,
                    (float) body.getWidth(), step - 1.5f);
    }
}

void Canvas::drawModule (juce::Graphics& g, juce::Rectangle<int> r, int index)
{
    static const char* titles[] { "1. VOCAL FILTER", "2. HARMONIC EXCITER", "3. ADVANCED DE-ESSER" };
    static const char* phase[] { "Phase 3", "Phase 4", "Phase 5" };
    drawPanel (g, r, titles[index]);
    g.setColour (text.withAlpha (0.45f));
    g.setFont (bold (16.0f));
    g.drawFittedText (juce::String ("Not implemented yet (") + phase[index] + ")\nAudio passes through unchanged",
                      r.reduced (10), juce::Justification::centred, 3);
}

void Canvas::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    drawPanel (g, header, {});
    g.setFont (bold (34.0f));
    auto title = header.withTrimmedLeft (340);
    g.setColour (text);
    g.drawText ("VOCAL EQUALIZER", title.removeFromLeft (310), juce::Justification::centredLeft);
    g.setColour (cyan);
    g.drawText ("R.R.", title.removeFromLeft (80), juce::Justification::centredLeft);

    drawPanel (g, eqPanel, "PARAMETRIC EQ");
    auto graph = eqPanel.reduced (12).withTrimmedTop (28);
    g.setColour (screen);
    g.fillRect (graph);
    g.setFont (bold (13.0f));
    auto plot = graph.reduced (44, 24).toFloat();

    for (float f : { 20.f, 50.f, 100.f, 200.f, 500.f, 1000.f, 2000.f, 5000.f, 10000.f, 20000.f })
    {
        const float x = plot.getX() + plot.getWidth() * std::log10 (f / 20.0f) / 3.0f;
        g.setColour (grid);
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (text);
        g.drawText (f < 1000 ? juce::String ((int) f) : juce::String ((int) f / 1000) + "k",
                    (int) x - 20, (int) plot.getBottom() + 4, 40, 16, juce::Justification::centred);
    }
    for (int db = -18; db <= 18; db += 6)
    {
        const float y = plot.getCentreY() - plot.getHeight() * (float) db / 36.0f;
        g.setColour (grid);
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (text);
        g.drawText (juce::String (db), graph.getX() + 4, (int) y - 8, 34, 16, juce::Justification::centredRight);
    }
    g.setColour (text.withAlpha (0.5f));
    g.drawText ("EQ bands and analyzer: not implemented yet (Phase 2)", plot, juce::Justification::centred);

    if (! expanded)
    {
        auto m = moduleArea;
        if (compact)
            drawModule (g, m, tab);
        else
        {
            const int w = m.getWidth();
            drawModule (g, m.removeFromLeft (w * 36 / 100).withTrimmedRight (8), 0);
            drawModule (g, m.removeFromLeft (w * 28 / 100).withTrimmedRight (8), 1);
            drawModule (g, m, 2);
        }
    }

    drawPanel (g, sidePanel, "OUTPUT & MASTER");
    g.setFont (bold (14.0f));
    const int column = (sidePanel.getWidth() - 24) / 2;
    g.drawText ("INPUT",  sidePanel.getX() + 12, sidePanel.getY() + 34, column, 20, juce::Justification::centred);
    g.drawText ("OUTPUT", sidePanel.getX() + 12 + column, sidePanel.getY() + 34, column, 20, juce::Justification::centred);
    g.drawText ("IN GAIN",  inKnob.getX(), inKnob.getY() - 18, inKnob.getWidth(), 18, juce::Justification::centred);
    g.drawText ("OUT GAIN", outKnob.getX(), outKnob.getY() - 18, outKnob.getWidth(), 18, juce::Justification::centred);
    for (int i = 0; i < 4; ++i)
        drawMeter (g, meterArea[i], level[i], clip[i]);
}

VocalEqEditor::VocalEqEditor (VocalEqProcessor& p) : AudioProcessorEditor (p), proc (p), canvas (p)
{
    setLookAndFeel (&lnf);
    canvas.compact  = (bool) p.apvts.state.getProperty ("compact", false);
    canvas.expanded = (bool) p.apvts.state.getProperty ("expanded", false);
    addAndMakeVisible (canvas);
    canvas.onViewChanged = [this]
    {
        proc.apvts.state.setProperty ("compact", canvas.compact, nullptr);
        proc.apvts.state.setProperty ("expanded", canvas.expanded, nullptr);
        applyViewMode (getWidth());
    };
    setResizable (true, true);

    int width = p.apvts.state.getProperty ("width", 0);
    if (width <= 0)
    {
        int screenHeight = 720;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            screenHeight = d->userArea.getHeight();
        canvas.compact = screenHeight < 900;       // first run on small screens
        width = juce::roundToInt ((float) baseSize().x * (float) screenHeight * 0.82f / (float) baseSize().y);
    }
    applyViewMode (width);
}

juce::Point<int> VocalEqEditor::baseSize() const
{
    return canvas.compact ? juce::Point<int> (1040, 760) : juce::Point<int> (1448, 1086);
}

void VocalEqEditor::applyViewMode (int width)
{
    const auto b = baseSize();
    const int minW = b.x * 6 / 10, maxW = b.x * 2;
    getConstrainer()->setFixedAspectRatio ((double) b.x / b.y);
    setResizeLimits (minW, minW * b.y / b.x, maxW, maxW * b.y / b.x);
    width = juce::jlimit (minW, maxW, width);
    setSize (width, width * b.y / b.x);
    resized();             // size may be unchanged while the layout changed
    canvas.resized();
}

void VocalEqEditor::resized()
{
    const auto b = baseSize();
    canvas.setBounds (0, 0, b.x, b.y);
    canvas.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) b.x));
    if (getWidth() > 0)
        proc.apvts.state.setProperty ("width", getWidth(), nullptr);
}
