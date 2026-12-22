#include "PluginEditor.h"

// Skin analogico: solo negro y plateado. Placa de metal cepillado, tornillos, perillas negras con
// anillo de puntos, botones cuadrados con LED y medidor VU de aguja.
namespace colours
{
    const juce::Colour bg     { 0xFF050505 };
    const juce::Colour text   { 0xFFECECEE };
    const juce::Colour silver { 0xFFC9C9CE };
    const juce::Colour dim    { 0xFF8D8D93 };
    const juce::Colour line   { 0xFF3D3D41 };
    const juce::Colour dotOff { 0xFF38383B };
    const juce::Colour dotOn  { 0xFFF2F2F4 };
}

BlackLookAndFeel::BlackLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, colours::bg);
    setColour (juce::Label::textColourId, colours::dim);
    setColour (juce::Slider::textBoxTextColourId, colours::text);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::textColourId, colours::text);
    setColour (juce::ComboBox::arrowColourId, colours::silver);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xFF0B0B0C));
    setColour (juce::PopupMenu::textColourId, colours::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xFF2A2A2D));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

// Base estatica de la perilla (sombra, borde plateado, estrias, tapa negra); se guarda en cache
juce::Image BlackLookAndFeel::getKnobBase (float br, float scale, bool hero)
{
    const auto key = std::make_tuple ((int) std::lround (br * 10.0f), (int) std::lround (scale * 10.0f), hero ? 1 : 0);
    if (auto it = knobCache.find (key); it != knobCache.end()) return it->second;

    const float outerR = hero ? br * 1.16f : br, margin = 20.0f, size = std::ceil (outerR * 2.0f + margin * 2.0f);
    juce::Image img (juce::Image::ARGB, (int) std::ceil (size * scale), (int) std::ceil (size * scale), true);
    juce::Graphics g (img);
    g.addTransform (juce::AffineTransform::scale (scale));
    const float cx = size * 0.5f, cy = size * 0.5f;

    juce::Path outer; outer.addEllipse (cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.95f), 12, { 0, 6 }).drawForPath (g, outer);

    // aro cromado (grueso en la perilla principal, fino en las demas)
    juce::ColourGradient chrome (juce::Colour (0xFFF4F4F6), cx - outerR * 0.8f, cy - outerR * 0.9f, juce::Colour (0xFF121214), cx + outerR * 0.8f, cy + outerR * 0.9f, false);
    chrome.addColour (0.30, juce::Colour (0xFF8C8C92)); chrome.addColour (0.50, juce::Colour (0xFFDADADE)); chrome.addColour (0.72, juce::Colour (0xFF34343A));
    g.setGradientFill (chrome);
    g.fillEllipse (cx - outerR, cy - outerR, outerR * 2.0f, outerR * 2.0f);
    const float inner = hero ? br * 1.04f : br * 0.94f;
    g.setColour (juce::Colour (0xFF08080A));
    g.fillEllipse (cx - inner, cy - inner, inner * 2.0f, inner * 2.0f);

    const float body = hero ? br : br * 0.92f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF3A3A3F), cx - body * 0.7f, cy - body * 0.85f, juce::Colour (0xFF060607), cx + body * 0.7f, cy + body * 0.95f, false));
    g.fillEllipse (cx - body, cy - body, body * 2.0f, body * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    for (int i = 0; i < 48; ++i)
    {
        const float a = (float) i * juce::MathConstants<float>::twoPi / 48.0f;
        g.drawLine (cx + body * 0.90f * std::sin (a), cy - body * 0.90f * std::cos (a), cx + body * 0.985f * std::sin (a), cy - body * 0.985f * std::cos (a), 1.0f);
    }

    const float fr = body * 0.82f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF303034), cx - fr * 0.45f, cy - fr * 0.6f, juce::Colour (0xFF09090A), cx + fr * 0.8f, cy + fr * 0.95f, true));
    g.fillEllipse (cx - fr, cy - fr, fr * 2.0f, fr * 2.0f);
    juce::Path sheen; sheen.addEllipse (cx - fr * 0.6f, cy - fr * 0.92f, fr * 1.2f, fr * 0.6f);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.12f), cx, cy - fr * 0.92f, juce::Colours::white.withAlpha (0.0f), cx, cy - fr * 0.3f, false));
    g.fillPath (sheen);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawEllipse (cx - fr, cy - fr, fr * 2.0f, fr * 2.0f, 1.4f);

    knobCache[key] = img;
    return img;
}

void BlackLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider& sl)
{
    const bool hero = (bool) sl.getProperties()["hero"];
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float a = startAngle + (endAngle - startAngle) * pos;

    const int N = 11;   // anillo de puntos: los activos se iluminan en blanco
    for (int i = 0; i < N; ++i)
    {
        const float t = (float) i / (float) (N - 1), ang = startAngle + (endAngle - startAngle) * t;
        const float px = c.x + r * 0.97f * std::sin (ang), py = c.y - r * 0.97f * std::cos (ang);
        const bool lit = t <= pos + 0.001f;
        const float rad = hero ? 2.4f : 1.9f;
        if (lit) { g.setColour (juce::Colours::white.withAlpha (0.16f)); g.fillEllipse (px - rad * 2.4f, py - rad * 2.4f, rad * 4.8f, rad * 4.8f); }
        g.setColour (lit ? colours::dotOn : colours::dotOff);
        g.fillEllipse (px - rad, py - rad, rad * 2.0f, rad * 2.0f);
    }

    const float br = r * (hero ? 0.74f : 0.68f);
    const float scale = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    auto base = getKnobBase (br, scale, hero);
    const float size = (float) base.getWidth() / scale;
    g.drawImage (base, juce::Rectangle<float> (c.x - size * 0.5f, c.y - size * 0.5f, size, size));

    const float fr = (hero ? br : br * 0.92f) * 0.82f;
    const juce::Point<float> p1 (c.x + fr * 0.50f * std::sin (a), c.y - fr * 0.50f * std::cos (a));
    const juce::Point<float> p2 (c.x + fr * 0.90f * std::sin (a), c.y - fr * 0.90f * std::cos (a));
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawLine (juce::Line<float> (p1.translated (0.0f, 1.2f), p2.translated (0.0f, 1.2f)), 4.0f);
    g.setColour (juce::Colour (0xFFF0F0F2));
    g.drawLine (juce::Line<float> (p1, p2), 3.0f);
}

void BlackLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& bt, bool highlighted, bool)
{
    auto r = bt.getLocalBounds().toFloat();
    const float d = 20.0f;
    juce::Rectangle<float> btn (r.getX() + 2.0f, r.getCentreY() - d * 0.5f, d, d);
    const bool on = bt.getToggleState();
    juce::Path shadow; shadow.addRoundedRectangle (btn, 3.0f);
    juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 6, { 0, 3 }).drawForPath (g, shadow);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF4A4A4F), 0, btn.getY(), juce::Colour (0xFF0E0E10), 0, btn.getBottom(), false));
    g.fillRoundedRectangle (btn, 3.0f);
    g.setColour (juce::Colours::white.withAlpha (0.18f));
    g.drawLine (btn.getX() + 3, btn.getY() + 1.0f, btn.getRight() - 3, btn.getY() + 1.0f, 1.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (btn, 3.0f, 1.0f);
    auto led = btn.reduced (5.0f);
    if (on) { g.setColour (juce::Colours::white.withAlpha (0.14f)); g.fillRoundedRectangle (led.expanded (3.0f), 3.0f); }
    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xFFFFFFFF) : juce::Colour (0xFF2A2A2D), 0, led.getY(), on ? juce::Colour (0xFFB4B4BA) : juce::Colour (0xFF0A0A0B), 0, led.getBottom(), false));
    g.fillRoundedRectangle (led, 2.0f);
    g.setColour (highlighted ? juce::Colours::white : (on ? colours::text : colours::dim));
    g.setFont (juce::FontOptions (12.5f));
    g.drawText (bt.getButtonText().toUpperCase(), r.withTrimmedLeft (d + 10.0f), juce::Justification::centredLeft);
}

void BlackLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF232326), 0, r.getY(), juce::Colour (0xFF08080A), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (colours::silver.withAlpha (0.5f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
    juce::Path arrow;
    const float cx = (float) w - 16.0f, cy = (float) h * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

// --------------------------------------------------------------------------------------------
LaMusicaEsDeRuzVocalEditor::Knob* LaMusicaEsDeRuzVocalEditor::addKnob (const char* id, const juce::String& label, bool hero)
{
    auto k = std::make_unique<Knob>();
    k->slider.getProperties().set ("hero", hero);
    k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 16);
    k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
    k->label.setText (label, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (juce::FontOptions (12.5f));
    addAndMakeVisible (k->slider);
    addAndMakeVisible (k->label);
    k->att = std::make_unique<SliderAtt> (processor.apvts, id, k->slider);
    knobs.push_back (std::move (k));
    return knobs.back().get();
}

LaMusicaEsDeRuzVocalEditor::Toggle* LaMusicaEsDeRuzVocalEditor::addToggle (const char* id, const juce::String& label)
{
    auto t = std::make_unique<Toggle>();
    t->button.setButtonText (label);
    addAndMakeVisible (t->button);
    t->att = std::make_unique<ButtonAtt> (processor.apvts, id, t->button);
    toggles.push_back (std::move (t));
    return toggles.back().get();
}

LaMusicaEsDeRuzVocalEditor::LaMusicaEsDeRuzVocalEditor (LaMusicaEsDeRuzVocalProcessor& p)
    : juce::AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setOpaque (true);
    startTimerHz (30);

    programBox.addItemList (LaMusicaEsDeRuzVocalProcessor::programNames(), 1);
    programBox.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
    programBox.onChange = [this] { processor.setCurrentProgram (programBox.getSelectedId() - 1); };
    addAndMakeVisible (programBox);

    panels.reserve (12);
    { Panel q; q.title = "COMPRESOR PUSH";   q.toggle = addToggle ("cla_on", "Activo");      q.knobs = { addKnob ("cla_amt", "Cantidad") }; panels.push_back (q); }
    { Panel q; q.title = "CUERPO Y BRILLO";                                                  q.knobs = { addKnob ("ott", "Cantidad") };     panels.push_back (q); }
    { Panel q; q.title = "COMPRESOR 4:1";    q.toggle = addToggle ("vc_on", "Activo");       q.knobs = { addKnob ("vc_amt", "Cantidad") };  panels.push_back (q); }
    { Panel q; q.title = "CORTE DE MEDIOS";                                                  q.knobs = { addKnob ("clean", "CLEAN") };      panels.push_back (q); }
    { Panel q; q.title = "GRAVES";           q.toggle = addToggle ("c6_on", "Control");      q.knobs = { addKnob ("bass", "Refuerzo") };    panels.push_back (q); }
    { Panel q; q.title = "ESPACIO";          q.toggle = addToggle ("space_on", "Activo");
      q.knobs = { addKnob ("space_mix", "Mezcla"), addKnob ("space_decay", "Decaimiento"), addKnob ("space_delay", "Eco"),
                  addKnob ("space_fb", "Repeticiones"), addKnob ("space_shimmer", "Shimmer") }; panels.push_back (q); }
    { Panel q; q.title = "LIMPIEZA";         q.toggle = addToggle ("hpf_on", "Pasa-altos");  q.extraToggles = { addToggle ("lpf_on", "Pasa-bajos") };
      q.knobs = { addKnob ("hpf_hz", "Graves"), addKnob ("lpf_hz", "Agudos") }; panels.push_back (q); }
    { Panel q; q.title = "MULTIBANDA";       q.toggle = addToggle ("mb_on", "Activa");       q.knobs = { addKnob ("mb_amt", "Cantidad") };  panels.push_back (q); }
    { Panel q; q.title = "SALIDA";           q.toggle = addToggle ("limiter_on", "Limitador");
      q.knobs = { addKnob ("out", "Volumen", true), addKnob ("ceiling", "Techo") }; panels.push_back (q); }

    setSize (940, 640);   // al final: resized() necesita los paneles ya creados
}

LaMusicaEsDeRuzVocalEditor::~LaMusicaEsDeRuzVocalEditor() { stopTimer(); setLookAndFeel (nullptr); }

void LaMusicaEsDeRuzVocalEditor::timerCallback()
{
    // medidor VU: 0 VU = -18 dBFS RMS; escala de -20 a +3 VU
    const float vu = processor.vuDb.load() + 18.0f;
    const float target = juce::jlimit (0.0f, 1.0f, (vu + 20.0f) / 23.0f);
    needle += (target - needle) * (target > needle ? 0.30f : 0.16f);
    repaint (vuRect);
}

void LaMusicaEsDeRuzVocalEditor::rebuildStaticLayer()
{
    const float scale = juce::jmax (1.0f, (float) juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->scale);
    staticScale = scale;
    staticLayer = juce::Image (juce::Image::ARGB, (int) (getWidth() * scale), (int) (getHeight() * scale), true);
    juce::Graphics g (staticLayer);
    g.addTransform (juce::AffineTransform::scale (scale));
    const float W = (float) getWidth(), H = (float) getHeight();
    g.fillAll (colours::bg);

    // placa de metal cepillado
    const float x0 = 6, y0 = 6, x1 = W - 6, y1 = H - 6;
    juce::Path fp; fp.addRoundedRectangle (x0, y0, x1 - x0, y1 - y0, 9.0f);
    juce::DropShadow (juce::Colours::black, 18, { 0, 6 }).drawForPath (g, fp);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF1D1D1F), 0, y0, juce::Colour (0xFF09090A), 0, y1, false));
    g.fillPath (fp);
    g.saveState();
    g.reduceClipRegion (fp);
    juce::Random br (7);
    for (float yy = y0; yy < y1; yy += 1.5f)
    {
        g.setColour ((br.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.012f + br.nextFloat() * 0.03f));
        g.drawHorizontalLine ((int) yy, x0, x1);
    }
    // anillos concentricos suaves detras de la perilla principal
    juce::Point<float> hc (W * 0.5f, H * 0.78f);
    for (auto& p : panels) if (p.title == "SALIDA" && !p.knobs.empty()) hc = p.knobs[0]->slider.getBounds().getCentre().toFloat();
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    for (float rr = 80.0f; rr < 520.0f; rr += 42.0f) g.drawEllipse (hc.x - rr, hc.y - rr, rr * 2.0f, rr * 2.0f, 1.0f);
    g.restoreState();
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.strokePath (fp, juce::PathStrokeType (1.3f));
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.strokePath (fp, juce::PathStrokeType (0.8f));

    // logo grabado
    g.setFont (juce::FontOptions (30.0f, juce::Font::bold | juce::Font::italic));
    g.setColour (juce::Colours::black.withAlpha (0.85f));
    g.drawText ("LaMusicaEsDeRuzVocal", 62, 20, 520, 36, juce::Justification::centredLeft);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white, 60.0f, 14.0f, juce::Colour (0xFF8A8A90), 60.0f, 50.0f, false));
    g.drawText ("LaMusicaEsDeRuzVocal", 60, 18, 520, 36, juce::Justification::centredLeft);
    g.setColour (colours::dim);
    g.setFont (juce::FontOptions (11.5f, juce::Font::italic));
    g.drawText ("by LaMusicaEsDeRuz", 63, 50, 300, 16, juce::Justification::centredLeft);

    // tornillos
    const juce::Point<float> sc[4] = { { x0 + 16, y0 + 16 }, { x1 - 16, y0 + 16 }, { x0 + 16, y1 - 16 }, { x1 - 16, y1 - 16 } };
    for (int i = 0; i < 4; ++i)
    {
        juce::Path sp; sp.addEllipse (sc[i].x - 6.5f, sc[i].y - 6.5f, 13.0f, 13.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.8f), 4, { 0, 2 }).drawForPath (g, sp);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xFFB4B4BA), sc[i].x - 3, sc[i].y - 4, juce::Colour (0xFF18181A), sc[i].x + 5, sc[i].y + 6, true));
        g.fillPath (sp);
        g.setColour (juce::Colours::black.withAlpha (0.85f));
        const float a = 0.5f + 0.9f * (float) i;
        g.drawLine (sc[i].x - 4.0f * std::cos (a), sc[i].y - 4.0f * std::sin (a), sc[i].x + 4.0f * std::cos (a), sc[i].y + 4.0f * std::sin (a), 1.6f);
    }

    // texto vertical del costado
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, 24.0f, H * 0.5f));
    g.setColour (juce::Colour (0xFF6A6A70));
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText ("D I G I T A L   V O C A L   C H A I N   U N I T", juce::Rectangle<float> (24.0f - 200.0f, H * 0.5f - 8.0f, 400.0f, 16.0f), juce::Justification::centred);
    g.restoreState();

    // titulos de seccion con lineas a los lados
    for (auto& p : panels)
    {
        const float ty = (float) p.bounds.getY() + 16.0f;
        const juce::FontOptions tf (12.0f, juce::Font::bold);
        g.setFont (tf);
        const float tw = juce::GlyphArrangement::getStringWidth (tf, p.title) + 6.0f;
        const float cx = (float) p.bounds.getCentreX();
        g.setColour (colours::line);
        g.drawLine ((float) p.bounds.getX() + 8.0f, ty, cx - tw * 0.5f - 8.0f, ty, 1.0f);
        g.drawLine (cx + tw * 0.5f + 8.0f, ty, (float) p.bounds.getRight() - 8.0f, ty, 1.0f);
        g.setColour (colours::silver);
        g.drawText (p.title, juce::Rectangle<float> (cx - tw * 0.5f - 4.0f, ty - 8.0f, tw + 8.0f, 16.0f), juce::Justification::centred);
    }

    // cara del medidor VU
    if (!vuRect.isEmpty())
    {
        auto v = vuRect.toFloat();
        juce::Path frame; frame.addRoundedRectangle (v, 6.0f);
        juce::DropShadow (juce::Colours::black.withAlpha (0.9f), 10, { 0, 4 }).drawForPath (g, frame);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xFFC8C8CD), 0, v.getY(), juce::Colour (0xFF3A3A3F), 0, v.getBottom(), false));
        g.fillPath (frame);
        auto face = v.reduced (3.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xFF1B1B1D), face.getCentreX(), face.getBottom(), juce::Colour (0xFF050506), face.getCentreX(), face.getY(), true));
        g.fillRoundedRectangle (face, 4.0f);
        g.saveState(); g.reduceClipRegion (face.toNearestInt());
        const float px = face.getCentreX(), py = face.getBottom() - 8.0f, R = face.getHeight() * 0.95f;
        auto pt = [&] (float rad, float t) { const float ang = juce::degreesToRadians (-50.0f + 100.0f * t); return juce::Point<float> (px + rad * std::sin (ang), py - rad * std::cos (ang)); };
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        for (int dB = -20; dB <= 3; ++dB)
        {
            const float t = (float) (dB + 20) / 23.0f;
            const bool major = dB == -20 || dB == -10 || dB == -7 || dB == -5 || dB == -3 || dB == 0 || dB == 3;
            g.setColour (dB >= 0 ? juce::Colours::white : colours::silver);
            g.drawLine (juce::Line<float> (pt (R * (major ? 0.82f : 0.88f), t), pt (R * 0.94f, t)), major ? 1.6f : 1.0f);
            if (major) { auto lp = pt (R * 0.72f, t); g.drawText (dB > 0 ? "+" + juce::String (dB) : juce::String (dB), juce::Rectangle<float> (lp.x - 14, lp.y - 6, 28, 12), juce::Justification::centred); }
        }
        g.setColour (colours::dim);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold | juce::Font::italic));
        g.drawText ("VU", juce::Rectangle<float> (face.getCentreX() - 20, face.getBottom() - 38, 40, 14), juce::Justification::centred);
        g.restoreState();
    }
}

void LaMusicaEsDeRuzVocalEditor::paint (juce::Graphics& g)
{
    if (staticLayer.isNull()) rebuildStaticLayer();
    g.drawImage (staticLayer, getLocalBounds().toFloat());

    if (!vuRect.isEmpty())
    {
        auto face = vuRect.toFloat().reduced (3.0f);
        const float px = face.getCentreX(), py = face.getBottom() - 8.0f, R = face.getHeight() * 0.95f;
        const float ang = juce::degreesToRadians (-50.0f + 100.0f * needle);
        g.saveState(); g.reduceClipRegion (face.toNearestInt());
        const juce::Point<float> tip (px + R * 0.90f * std::sin (ang), py - R * 0.90f * std::cos (ang));
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawLine (px + 2.0f, py + 2.0f, tip.x + 2.0f, tip.y + 2.0f, 2.2f);
        g.setColour (juce::Colours::white);
        g.drawLine (px, py, tip.x, tip.y, 1.6f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xFFE0E0E4), px - 4, py - 4, juce::Colour (0xFF2A2A2E), px + 5, py + 5, true));
        g.fillEllipse (px - 7.0f, py - 7.0f, 14.0f, 14.0f);
        g.restoreState();
        g.setColour (juce::Colours::white.withAlpha (0.05f));          // reflejo del cristal
        g.fillRoundedRectangle (face.removeFromTop (face.getHeight() * 0.42f), 4.0f);
    }
}

void LaMusicaEsDeRuzVocalEditor::resized()
{
    programBox.setBounds (getWidth() - 56 - 260, 24, 260, 30);

    const int m = 42, gap = 10;
    const int w = getWidth() - m - 26;
    int y = 76;
    auto place = [&] (size_t index, juce::Rectangle<int> r)
    {
        auto& p = panels[index];
        p.bounds = r;
        auto inner = r.reduced (8, 0).withTrimmedTop (52).withTrimmedBottom (6);
        if (p.toggle) p.toggle->button.setBounds (r.getX() + 10, r.getY() + 28, 112, 20);
        int ex = 0;
        for (auto* t : p.extraToggles) t->button.setBounds (r.getX() + 10 + 124 * (++ex), r.getY() + 28, 112, 20);
        if (!p.knobs.empty())
        {
            const int kw = inner.getWidth() / (int) p.knobs.size();
            for (size_t i = 0; i < p.knobs.size(); ++i)
            {
                auto cell = inner.withX (inner.getX() + (int) i * kw).withWidth (kw);
                p.knobs[i]->label.setBounds (cell.removeFromBottom (18));
                p.knobs[i]->slider.setBounds (cell);
                if (p.title == "SALIDA" && i == 0)   // perilla principal, mas grande
                {
                    auto hc = juce::Rectangle<int> (r.getX() + r.getWidth() * 38 / 100, r.getY() + 22, r.getWidth() * 34 / 100, r.getHeight() - 22 - 6);
                    p.knobs[0]->label.setBounds (hc.removeFromBottom (18)); p.knobs[0]->slider.setBounds (hc);
                }
                if (p.title == "SALIDA" && i == 1)
                {
                    auto cc = juce::Rectangle<int> (r.getX() + r.getWidth() * 76 / 100, r.getY() + 52, r.getWidth() * 20 / 100, r.getHeight() - 52 - 6);
                    p.knobs[1]->label.setBounds (cc.removeFromBottom (18)); p.knobs[1]->slider.setBounds (cc);
                }
            }
        }
    };
    // fila A: 5 paneles
    const int wa = (w - 4 * gap) / 5, ha = 170;
    for (int i = 0; i < 5; ++i) place ((size_t) i, { m + i * (wa + gap), y, wa, ha });
    y += ha + gap;
    // fila B: espacio + limpieza
    const int hb = 190, wsp = (w - gap) * 60 / 100;
    place (5, { m, y, wsp, hb });
    place (6, { m + wsp + gap, y, w - wsp - gap, hb });
    y += hb + gap;
    // fila C: multibanda + salida
    const int hc = 170, wmb = (w - gap) * 32 / 100;
    place (7, { m, y, wmb, hc });
    place (8, { m + wmb + gap, y, w - wmb - gap, hc });
    vuRect = { panels[8].bounds.getX() + 14, panels[8].bounds.getY() + 54, 190, 102 };

    rebuildStaticLayer();
}
