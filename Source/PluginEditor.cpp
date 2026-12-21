#include "PluginEditor.h"

namespace
{
    const juce::Colour bone   { 0xffe8e6e1 };
    const juce::Colour ash    { 0xff8a8a88 };
    const juce::Colour pitch  { 0xff050505 };

    juce::Font grimFont (float height, bool bold = true)
    {
       #if JUCE_MAC
        const juce::String face = "Times New Roman";
       #else
        const juce::String face = juce::Font::getDefaultSerifFontName();
       #endif
        return juce::Font (juce::FontOptions (face, height, bold ? juce::Font::bold : juce::Font::plain));
    }

    // Rekursiv kal gren – ritas en gång i bakgrundsbilden
    void branch (juce::Graphics& g, juce::Random& rnd, juce::Point<float> p, float angle, float len, float thick, int depth)
    {
        if (depth <= 0 || len < 3.0f) return;
        juce::Point<float> end = p + juce::Point<float> (std::sin (angle), -std::cos (angle)) * len;
        g.drawLine ({ p, end }, thick);
        const int kids = 2 + rnd.nextInt (2);
        for (int k = 0; k < kids; ++k)
            branch (g, rnd, end, angle + (rnd.nextFloat() - 0.5f) * 1.4f,
                    len * (0.55f + 0.25f * rnd.nextFloat()), thick * 0.65f, depth - 1);
    }
}

//==============================================================================
GrimLookAndFeel::GrimLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, bone);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, bone);
    setColour (juce::ComboBox::backgroundColourId, pitch);
    setColour (juce::ComboBox::textColourId, bone);
    setColour (juce::ComboBox::outlineColourId, ash);
    setColour (juce::ComboBox::arrowColourId, bone);
    setColour (juce::PopupMenu::backgroundColourId, pitch);
    setColour (juce::PopupMenu::textColourId, bone);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, bone);
    setColour (juce::PopupMenu::highlightedTextColourId, pitch);
}

void GrimLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const float alpha = s.isEnabled() ? 1.0f : 0.25f;

    // Skrapade skalstreck runt ratten
    juce::Random rnd ((juce::int64) (s.getName().hashCode()));
    for (int i = 0; i <= 20; ++i)
    {
        const float a = startAngle + (endAngle - startAngle) * (float) i / 20.0f;
        const float r1 = radius * (0.86f + 0.04f * rnd.nextFloat());
        const float r2 = radius * (i % 5 == 0 ? 1.02f : 0.95f);
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.setColour ((a <= angle ? bone : ash.withAlpha (0.35f)).withMultipliedAlpha (alpha));
        g.drawLine ({ c + dir * r1, c + dir * r2 }, i % 5 == 0 ? 1.6f : 0.9f);
    }

    // Kroppen: svart, ojämn kant
    const float body = radius * 0.74f;
    g.setColour (pitch);
    g.fillEllipse (c.x - body, c.y - body, body * 2, body * 2);

    juce::Path rim;
    for (int i = 0; i <= 48; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
        const float rr = body * (0.97f + 0.06f * rnd.nextFloat());
        const auto pt = c + juce::Point<float> (std::sin (a), -std::cos (a)) * rr;
        if (i == 0) rim.startNewSubPath (pt); else rim.lineTo (pt);
    }
    rim.closeSubPath();
    g.setColour (bone.withAlpha (0.75f * alpha));
    g.strokePath (rim, juce::PathStrokeType (1.3f));

    // Visare: avsmalnande spjut
    juce::Path spear;
    spear.addTriangle (-2.6f, -body * 0.18f, 2.6f, -body * 0.18f, 0.0f, -body * 1.02f);
    g.setColour (bone.withMultipliedAlpha (alpha));
    g.fillPath (spear, juce::AffineTransform::rotation (angle).translated (c));
}

void GrimLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.5f);
    const bool on = b.getToggleState();
    g.setColour (on ? bone : pitch);
    g.fillRect (r);
    g.setColour (highlighted ? bone : ash);
    g.drawRect (r, 1.2f);
    g.setColour (on ? pitch : bone);
    g.setFont (grimFont (15.0f));
    g.drawFittedText (b.getButtonText(), r.toNearestInt(), juce::Justification::centred, 1);
}

void GrimLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    g.setColour (pitch);
    g.fillRect (0, 0, w, h);
    g.setColour (ash);
    g.drawRect (0, 0, w, h, 1);
    juce::Path arrow;
    arrow.addTriangle ((float) w - 18.0f, (float) h * 0.4f, (float) w - 8.0f, (float) h * 0.4f, (float) w - 13.0f, (float) h * 0.65f);
    g.setColour (bone);
    g.fillPath (arrow);
}

juce::Font GrimLookAndFeel::getComboBoxFont (juce::ComboBox&) { return grimFont (15.0f, false); }
juce::Font GrimLookAndFeel::getPopupMenuFont() { return grimFont (16.0f, false); }

//==============================================================================
DodEditor::DodEditor (DodProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);

    const std::vector<std::pair<const char*, const char*>> defs {
        { "input", "INPUT" }, { "gate", "GATE" }, { "gateRelease", "RELEASE" }, { "tight", "TIGHT" },
        { "boost", "BOOST" }, { "drive", "DRIVE" }, { "raw", "RÅ" }, { "output", "OUTPUT" },
        { "bass", "BAS" }, { "mid", "MELLAN" }, { "midFreq", "MELLAN HZ" }, { "treble", "DISKANT" },
        { "presence", "PRESENCE" }, { "xover", "CROSSOVER" }, { "lowLevel", "REN BOTTEN" }, { "mix", "MIX" },
        { "delayTime", "DELAY TID" }, { "delayFeedback", "FEEDBACK" }, { "delayMix", "DELAY MIX" },
        { "reverbSize", "REVERB" }, { "reverbDark", "MÖRKER" }, { "reverbMix", "REVERB MIX" },
    };

    for (auto& [id, name] : defs)
    {
        Knob k;
        k.id = id;
        k.slider = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        k.slider->setName (id);
        k.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 18);
        k.slider->setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        k.slider->setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        k.label = std::make_unique<juce::Label> (juce::String(), juce::String::fromUTF8 (name));
        k.label->setFont (grimFont (16.0f));
        k.label->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*k.slider);
        addAndMakeVisible (*k.label);
        k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, *k.slider);
        knobs.push_back (std::move (k));
    }

    // Lägesknappar (styr choice-parametern "mode")
    auto setMode = [this] (int m)
    {
        if (auto* param = proc.apvts.getParameter ("mode"))
            param->setValueNotifyingHost (param->convertTo0to1 ((float) m));
    };
    guitarBtn.onClick = [setMode] { setMode (0); };
    bassBtn.onClick   = [setMode] { setMode (1); };
    guitarBtn.setClickingTogglesState (false);
    bassBtn.setClickingTogglesState (false);
    addAndMakeVisible (guitarBtn);
    addAndMakeVisible (bassBtn);

    // Förstärkare och kabinett/IR
    auto fillFromChoice = [this] (juce::ComboBox& box, const char* id)
    {
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (c->choices, 1);
        addAndMakeVisible (box);
    };
    fillFromChoice (ampBox, "amp");
    fillFromChoice (cabBox, "cabinet");
    ampAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "amp", ampBox);
    cabAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "cabinet", cabBox);

    loadIRBtn.setColour (juce::TextButton::buttonColourId, pitch);
    loadIRBtn.setColour (juce::TextButton::textColourOffId, bone);
    loadIRBtn.setTooltip ("Ladda en egen impulssvarsfil (WAV/AIFF)");
    loadIRBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Välj impulssvar (IR)", proc.getUserIRFile(), "*.wav;*.aif;*.aiff");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc)
                              {
                                  const auto f = fc.getResult();
                                  if (f.existsAsFile())
                                      proc.loadUserIR (f);
                              });
    };
    addAndMakeVisible (loadIRBtn);

    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setTextWhenNothingSelected ("PRESETS");
    presetBox.onChange = [this]
    {
        if (presetBox.getSelectedId() > 0)
            proc.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    setSize (980, 720);
    timerCallback();
    startTimerHz (15);
}

DodEditor::~DodEditor()
{
    setLookAndFeel (nullptr);
}

void DodEditor::timerCallback()
{
    const bool bass = proc.apvts.getRawParameterValue ("mode")->load() > 0.5f;
    guitarBtn.setToggleState (! bass, juce::dontSendNotification);
    bassBtn.setToggleState (bass, juce::dontSendNotification);

    if (bass != lastBassMode || ! isShowing())
    {
        for (auto& k : knobs)
            if (k.id == "xover" || k.id == "lowLevel")
            {
                k.slider->setEnabled (bass);
                k.label->setAlpha (bass ? 1.0f : 0.3f);
            }
        lastBassMode = bass;
    }
}

void DodEditor::renderBackground()
{
    const int w = getWidth(), h = getHeight();
    if (w <= 0 || h <= 0) return;

    background = juce::Image (juce::Image::RGB, w, h, true);
    juce::Graphics g (background);
    juce::Random rnd (666);

    g.fillAll (pitch);

    // Kall dimma upptill
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1f24), (float) w * 0.5f, 0.0f,
                                             pitch, (float) w * 0.5f, (float) h * 0.75f, false));
    g.fillRect (0, 0, w, h);

    // Kal skog längs nederkanten
    g.setColour (juce::Colour (0xff141518));
    for (int t = 0; t < 26; ++t)
    {
        const float x = rnd.nextFloat() * (float) w;
        const float len = 40.0f + rnd.nextFloat() * 90.0f;
        branch (g, rnd, { x, (float) h + 5.0f }, (rnd.nextFloat() - 0.5f) * 0.25f, len, 3.0f + rnd.nextFloat() * 3.0f, 6);
    }

    // Grovt brus: som en sönderkopierad kassettomslag-xerox
    for (int i = 0; i < w * h / 7; ++i)
    {
        const int px = rnd.nextInt (w), py = rnd.nextInt (h);
        const auto v = (juce::uint8) rnd.nextInt (60);
        g.setColour (juce::Colour (v, v, v).withAlpha (0.55f));
        g.fillRect (px, py, 1, 1);
    }
    // Repor
    for (int i = 0; i < 40; ++i)
    {
        g.setColour (bone.withAlpha (0.03f + 0.05f * rnd.nextFloat()));
        const float x0 = rnd.nextFloat() * (float) w, y0 = rnd.nextFloat() * (float) h;
        g.drawLine (x0, y0, x0 + (rnd.nextFloat() - 0.5f) * 40.0f, y0 + rnd.nextFloat() * 160.0f, 0.7f);
    }

    // --- Loggan: DÖD med tornar ---
    const juce::String title ("DOD");
    auto font = grimFont (96.0f);
    juce::GlyphArrangement ga;
    ga.addLineOfText (font, title, 0.0f, 0.0f);
    const auto tb = ga.getBoundingBox (0, -1, true);
    const float ox = ((float) w - tb.getWidth()) * 0.5f - tb.getX();
    const float oy = 92.0f;

    juce::Path logo;
    ga.createPath (logo);
    logo.applyTransform (juce::AffineTransform::translation (ox, oy));
    const auto lb = logo.getBounds();

    juce::Path thorns;
    for (int i = 0; i < ga.getNumGlyphs(); ++i)
    {
        auto gb = ga.getBoundingBox (i, 1, true).translated (ox, oy);
        if (gb.getWidth() < 2.0f) continue;
        const int nUp = (i == 1 ? 0 : 1 + rnd.nextInt (2)), nDown = 1 + rnd.nextInt (3);
        for (int k = 0; k < nUp; ++k)
        {
            const float x = gb.getX() + gb.getWidth() * (0.15f + 0.7f * rnd.nextFloat());
            const float top = lb.getY() + 6.0f;
            const float len = 10.0f + rnd.nextFloat() * 26.0f;
            const float lean = (rnd.nextFloat() - 0.5f) * 14.0f;
            thorns.addTriangle (x - 2.2f, top + 4.0f, x + 2.2f, top + 4.0f, x + lean, top - len);
        }
        for (int k = 0; k < nDown; ++k)
        {
            const float x = gb.getX() + gb.getWidth() * (0.1f + 0.8f * rnd.nextFloat());
            const float bot = lb.getBottom() - 6.0f;
            const float len = 12.0f + rnd.nextFloat() * 38.0f;
            const float lean = (rnd.nextFloat() - 0.5f) * 18.0f;
            thorns.addTriangle (x - 2.0f, bot - 4.0f, x + 2.0f, bot - 4.0f, x + lean, bot + len);
        }
    }
    // Horisontella taggar ut från första och sista bokstaven
    thorns.addTriangle (lb.getX() + 4, lb.getCentreY() - 3, lb.getX() + 4, lb.getCentreY() + 3, lb.getX() - 45, lb.getCentreY() + 6);
    thorns.addTriangle (lb.getRight() - 4, lb.getCentreY() - 3, lb.getRight() - 4, lb.getCentreY() + 3, lb.getRight() + 45, lb.getCentreY() + 6);

    // Ö-prickar: två vassa ruter ovanför mittenbokstaven
    {
        const auto ob = ga.getBoundingBox (1, 1, true).translated (ox, oy);
        const auto gb = logo.getBounds();
        const float y = gb.getY() - 16.0f, r = 9.0f;
        for (float fx : { 0.32f, 0.68f })
        {
            const float x = ob.getX() + ob.getWidth() * fx;
            juce::Path dia;
            dia.startNewSubPath (x, y - r * 1.6f);
            dia.lineTo (x + r * 0.8f, y);
            dia.lineTo (x, y + r * 1.6f);
            dia.lineTo (x - r * 0.8f, y);
            dia.closeSubPath();
            thorns.addPath (dia);
        }
    }

    g.setColour (bone);
    g.fillPath (logo);
    g.fillPath (thorns);

    // Skrapa ut lite av loggan så den ser stencilerad ut
    g.setColour (pitch);
    for (int i = 0; i < 260; ++i)
    {
        const float x = lb.getX() + rnd.nextFloat() * lb.getWidth();
        const float y = lb.getY() + rnd.nextFloat() * lb.getHeight();
        g.fillRect (x, y, 1.0f + rnd.nextFloat() * 2.0f, 1.0f);
    }

    g.setColour (ash);
    g.setFont (grimFont (14.0f, false));
    g.drawText (juce::String::fromUTF8 ("— RÅ BLACK METAL-FÖRSTÄRKARE FÖR GITARR & BAS —"),
                0, (int) lb.getBottom() + 34, w, 18, juce::Justification::centred);

    // Sektionslinjer
    g.setColour (ash.withAlpha (0.35f));
    g.drawHorizontalLine (176, 30.0f, (float) w - 30.0f);
    g.drawHorizontalLine (350, 30.0f, (float) w - 30.0f);
    g.drawHorizontalLine (524, 30.0f, (float) w - 30.0f);

    g.setFont (grimFont (12.0f, false));
    g.setColour (ash.withAlpha (0.8f));
    g.drawText (juce::String::fromUTF8 ("FÖRSTÄRKARE"), 30, 58, 230, 14, juce::Justification::left);
    g.drawText (juce::String::fromUTF8 ("KABINETT / IMPULS"), w - 340, 58, 310, 14, juce::Justification::right);
}

void DodEditor::paint (juce::Graphics& g)
{
    if (background.isNull() || background.getWidth() != getWidth() || background.getHeight() != getHeight())
        renderBackground();
    g.drawImageAt (background, 0, 0);
}

void DodEditor::resized()
{
    renderBackground();

    // Topprad: läge, kabinett, presets
    guitarBtn.setBounds (30, 24, 90, 30);
    bassBtn.setBounds (124, 24, 70, 30);
    presetBox.setBounds (getWidth() - 340, 24, 310, 30);
    ampBox.setBounds (30, 74, 230, 28);
    cabBox.setBounds (getWidth() - 250, 74, 220, 28);
    loadIRBtn.setBounds (getWidth() - 340, 74, 84, 28);

    // Två rader med 8 rattar
    const int left = 30, width = getWidth() - 60;
    const int knobW = width / 8;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int row = (int) i / 8, col = (int) i % 8;
        const int x = left + col * knobW + (row == 2 ? knobW : 0); // effektraden centrerad
        const int y = 184 + row * 174;
        knobs[i].label->setBounds (x, y, knobW, 20);
        knobs[i].slider->setBounds (x + 8, y + 22, knobW - 16, 140);
    }
}
