#include "PluginEditor.h"

namespace
{
    const juce::Colour cream  (0xffe8d9b5);
    const juce::Colour amber  (0xffd9a441);
    const juce::Colour darkBg (0xff1c1a18);
}

//==============================================================================
VintageLookAndFeel::VintageLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, cream);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, cream);
    setColour (juce::ComboBox::backgroundColourId, darkBg);
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0x66e8d9b5));
    setColour (juce::ComboBox::arrowColourId, amber);
    setColour (juce::PopupMenu::backgroundColourId, darkBg);
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff6b3f22));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void VintageLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                           juce::Slider&)
{
    const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();

    // Schatten
    g.setColour (juce::Colour (0x88000000));
    g.fillEllipse (c.x - r + 2.0f, c.y - r + 3.0f, r * 2.0f, r * 2.0f);

    // Knopfkörper
    juce::ColourGradient grad (juce::Colour (0xff5a544c), c.x - r * 0.5f, c.y - r * 0.6f,
                               juce::Colour (0xff1e1c19), c.x + r * 0.6f, c.y + r * 0.8f, false);
    g.setGradientFill (grad);
    g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

    g.setColour (juce::Colour (0xff0d0c0b));
    g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 1.5f);

    // Skalenbogen
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r + 3.0f, r + 3.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0x33e8d9b5));
    g.strokePath (arc, juce::PathStrokeType (1.2f));

    // Zeiger
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    juce::Path p;
    p.addRoundedRectangle (-1.8f, -r + 2.0f, 3.6f, r * 0.55f, 1.0f);
    g.setColour (amber);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
TriMoogEditor::TriMoogEditor (TriMoogProcessor& p)
    : juce::AudioProcessorEditor (&p),
      proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setResizable (false, false);
    setSize (1000, 615);

    // --- Oszillatoren ---
    sections.push_back ({ "OSCILLATORS", { 20, 70, 510, 260 } });
    for (int i = 0; i < 3; ++i)
    {
        const int x = 32 + i * 165;
        const juce::String n (i + 1);
        addCombo ("wave" + n, "OSC " + n + " WAVE", x, 108, 150);
        addCombo ("oct" + n, "OSC " + n + " RANGE", x, 158, 150);
        addKnob ("lvl" + n, "LEVEL", x, 208);
        if (i == 0)
            addKnob ("pw", "PULSE WIDTH", x + 78, 208);
        else
            addKnob (i == 1 ? "fine2" : "fine3", "FINE", x + 78, 208);
    }

    // --- Filter ---
    sections.push_back ({ "FILTER", { 545, 70, 440, 260 } });
    addKnob ("cutoff",   "CUTOFF",    555, 102);
    addKnob ("res",      "RESONANCE", 639, 102);
    addKnob ("fltamt",   "ENV AMOUNT", 723, 102);
    addKnob ("keytrack", "KEYTRACK",  807, 102);
    addKnob ("noise",    "NOISE",     891, 102);
    addKnob ("fA", "FLT ATTACK",  555, 212);
    addKnob ("fD", "FLT DECAY",   639, 212);
    addKnob ("fS", "FLT SUSTAIN", 723, 212);
    addKnob ("fR", "FLT RELEASE", 807, 212);

    // --- Amp-Hüllkurve ---
    sections.push_back ({ "AMPLIFIER", { 20, 340, 335, 125 } });
    addKnob ("aA", "ATTACK",  30, 366);
    addKnob ("aD", "DECAY",   110, 366);
    addKnob ("aS", "SUSTAIN", 190, 366);
    addKnob ("aR", "RELEASE", 270, 366);

    // --- Modulation ---
    sections.push_back ({ "MODULATION", { 365, 340, 335, 125 } });
    addKnob ("lfoRate",  "LFO RATE",    375, 366);
    addKnob ("lfoPitch", "LFO > PITCH", 455, 366);
    addKnob ("lfoFilt",  "LFO > FILTER", 535, 366);
    addKnob ("glide",    "GLIDE",       615, 366);

    // --- Master ---
    sections.push_back ({ "MASTER / FX", { 710, 340, 275, 125 } });
    addKnob ("drift",  "DRIFT",  720, 366);
    addKnob ("chorus", "CHORUS", 804, 366);
    addKnob ("master", "MASTER", 888, 366);

    // --- Klaviatur ---
    keyboard.setBounds (20, 478, 960, 122);
    keyboard.setAvailableRange (36, 96);
    keyboard.setKeyWidth (26.0f);
    keyboard.setLowestVisibleKey (36);
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, amber.withAlpha (0.8f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, amber.withAlpha (0.3f));
    addAndMakeVisible (keyboard);
}

TriMoogEditor::~TriMoogEditor()
{
    setLookAndFeel (nullptr);
}

void TriMoogEditor::addKnob (const juce::String& id, const juce::String& text, int x, int y)
{
    auto k = std::make_unique<Knob>();

    k->l.setText (text, juce::dontSendNotification);
    k->l.setJustificationType (juce::Justification::centred);
    k->l.setFont (juce::Font (11.0f, juce::Font::bold));
    k->l.setColour (juce::Label::textColourId, cream);
    k->l.setBounds (x, y, 76, 14);

    k->s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    k->s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f,
                              juce::MathConstants<float>::pi * 2.8f, true);
    k->s.setBounds (x, y + 14, 76, 78);

    addAndMakeVisible (k->l);
    addAndMakeVisible (k->s);

    k->a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k->s);
    knobs.push_back (std::move (k));
}

void TriMoogEditor::addCombo (const juce::String& id, const juce::String& text, int x, int y, int w)
{
    auto c = std::make_unique<Combo>();

    c->l.setText (text, juce::dontSendNotification);
    c->l.setJustificationType (juce::Justification::centredLeft);
    c->l.setFont (juce::Font (11.0f, juce::Font::bold));
    c->l.setColour (juce::Label::textColourId, cream);
    c->l.setBounds (x, y, w, 14);

    c->c.setBounds (x, y + 16, w, 24);

    if (auto* param = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
        c->c.addItemList (param->choices, 1);

    addAndMakeVisible (c->l);
    addAndMakeVisible (c->c);

    c->a = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c->c);
    combos.push_back (std::move (c));
}

void TriMoogEditor::paint (juce::Graphics& g)
{
    const auto w = (float) getWidth();
    const auto h = (float) getHeight();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff34302b), 0.0f, 0.0f,
                                             juce::Colour (0xff1d1a17), 0.0f, h, false));
    g.fillAll();

    // Holzseiten
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6b3f22), 0.0f, 0.0f,
                                             juce::Colour (0xff3d2212), 14.0f, 0.0f, false));
    g.fillRect (0.0f, 0.0f, 14.0f, h);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d2212), w - 14.0f, 0.0f,
                                             juce::Colour (0xff6b3f22), w, 0.0f, false));
    g.fillRect (w - 14.0f, 0.0f, 14.0f, h);

    // Titel
    g.setColour (cream);
    g.setFont (juce::Font (30.0f, juce::Font::bold));
    g.drawText ("TRIMOOG 6", 28, 10, 400, 40, juce::Justification::centredLeft);
    g.setColour (amber);
    g.setFont (juce::Font (12.0f, juce::Font::bold));
    g.drawText ("POLYPHONIC ANALOG SYNTHESIZER", getWidth() - 400, 10, 372, 40, juce::Justification::centredRight);

    // Sektionen
    for (const auto& s : sections)
    {
        g.setColour (juce::Colour (0x66000000));
        g.fillRoundedRectangle (s.r.toFloat(), 8.0f);
        g.setColour (juce::Colour (0x44e8d9b5));
        g.drawRoundedRectangle (s.r.toFloat().reduced (0.5f), 8.0f, 1.0f);
        g.setColour (amber);
        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (s.name, s.r.getX() + 12, s.r.getY() + 6, s.r.getWidth() - 24, 16,
                    juce::Justification::centredLeft);
    }
}
