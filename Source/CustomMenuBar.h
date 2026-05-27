#pragma once
#include <JuceHeader.h>
#include "ITSoundsLookAndFeel.h"


class CustomMenuBar : public juce::Component
{
public:
    static const int BAR_H  = 26;
    static const int H_PAD  = 16;

    explicit CustomMenuBar(juce::MenuBarModel& model)
        : menuModel(model)
    {
        setRepaintsOnMouseActivity(false);
        setWantsKeyboardFocus(false);
        refresh();
    }

    void refresh()
    {
        menuNames = menuModel.getMenuBarNames();
        buildWidths();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(Colors::bg2);
        g.setFont(itemFont());

        for (int i = 0; i < menuNames.size(); ++i)
        {
            auto r = boundsOf(i);
            bool isOpen  = (i == openItem);
            bool isHover = (i == hoverItem) && !isOpen;

            if (isOpen) {
                g.setColour(Colors::bg4);
                g.fillRect(r);
            } else if (isHover) {
                g.setColour(Colors::bg3);
                g.fillRect(r);
            }

            g.setColour(isOpen  ? Colors::accent2 :
                        isHover ? Colors::text1    :
                                  Colors::text2);
            g.drawText(menuNames[i], r, juce::Justification::centred, false);
        }

        g.setColour(Colors::border);
        g.drawLine(0.0f, (float)(getHeight() - 1),
                   (float)getWidth(), (float)(getHeight() - 1), 1.0f);
    }

    void mouseEnter(const juce::MouseEvent& e) override
    {
        setHover(hitTest(e.getPosition()));
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        setHover(hitTest(e.getPosition()));
    }

    void mouseExit(const juce::MouseEvent& /*e*/) override
    {
        if (openItem < 0)
            setHover(-1);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        int idx = hitTest(e.getPosition());
        if (idx < 0) return;

        if (idx == openItem) {
            juce::PopupMenu::dismissAllActiveMenus();
            closeMenu();
            return;
        }

        openMenuAt(idx);
    }

private:
    juce::MenuBarModel& menuModel;
    juce::StringArray   menuNames;
    std::vector<int>    widths;

    int hoverItem = -1;
    int openItem  = -1;

    static juce::Font itemFont()
    {
        return juce::Font(juce::FontOptions(ITSoundsLookAndFeel::APP_FONT_NAME, 15.0f, juce::Font::plain));
    }

    void buildWidths()
    {
        auto f = itemFont();
        widths.clear();
        for (auto& n : menuNames)
        {
            juce::GlyphArrangement ga;
            ga.addLineOfText(f, n, 0.0f, 0.0f);
            int w = juce::roundToInt(ga.getBoundingBox(0, -1, true).getWidth()) + H_PAD * 2;
            widths.push_back(w);
        }
    }

    juce::Rectangle<int> boundsOf(int i) const
    {
        if (i < 0 || i >= (int)widths.size()) return {};
        int x = 0;
        for (int j = 0; j < i; ++j) x += widths[j];
        return { x, 0, widths[i], getHeight() };
    }

    int hitTest(juce::Point<int> p) const
    {
        for (int i = 0; i < (int)widths.size(); ++i)
            if (boundsOf(i).contains(p))
                return i;
        return -1;
    }

    void setHover(int idx)
    {
        if (idx == hoverItem) return;
        hoverItem = idx;
        repaint();
    }

    void closeMenu()
    {
        openItem  = -1;
        hoverItem = -1;
        repaint();
    }

    void openMenuAt(int index)
    {
        juce::PopupMenu::dismissAllActiveMenus();

        openItem  = index;
        hoverItem = index;
        repaint();

        auto menu    = menuModel.getMenuForIndex(index, menuNames[index]);
        auto screenR = localAreaToGlobal(boundsOf(index));

        menu.showMenuAsync(
            juce::PopupMenu::Options()
                .withTargetComponent(this)
                .withTargetScreenArea(screenR)
                .withMinimumWidth(screenR.getWidth()),
            [this, index](int result)
            {
                closeMenu();
                if (result != 0)
                    menuModel.menuItemSelected(result, index);
            });
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CustomMenuBar)
};
