#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Perillas estriadas vectoriales, menú y selector de presets
class CustomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CustomLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, juce::Colour (0xffd8d8d8));
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1c1c1e));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff9b1c22));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
        const float r = (float) juce::jmin (w, h) * 0.5f - 4.0f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        auto circle = [c] (float rad) { return juce::Rectangle<float> (rad * 2, rad * 2).withCentre (c); };

        g.setColour (juce::Colours::black.withAlpha (0.4f));
        g.fillEllipse (circle (r + 1).translated (2.0f, 4.0f));

        // cuerpo estriado (gira con el valor)
        juce::Path grip;
        grip.addStar (c, 28, r - 1.8f, r + 1.0f, angle);
        g.setGradientFill ({ juce::Colour (0xff4a4a4d), c.x - r, c.y - r, juce::Colour (0xff101011), c.x + r, c.y + r, false });
        g.fillPath (grip);

        g.setGradientFill ({ juce::Colour (0xff38383b), c.x, c.y - r, juce::Colour (0xff202022), c.x, c.y + r, false });
        g.fillEllipse (circle (r * 0.76f));
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (circle (r * 0.76f), 1.2f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-2.2f, -r * 0.92f, 4.4f, r * 0.5f, 2.0f);
        g.setColour (juce::Colour ((juce::uint32) (juce::int64) s.getProperties().getWithDefault ("tint", (juce::int64) 0xffeeeeee)));
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override { return juce::Font (juce::FontOptions (21.0f)); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override {}
    void positionComboBoxText (juce::ComboBox& box, juce::Label& l) override
    {
        l.setBounds (8, 0, box.getWidth() - 12, box.getHeight());
        l.setFont (getComboBoxFont (box));
    }
};
