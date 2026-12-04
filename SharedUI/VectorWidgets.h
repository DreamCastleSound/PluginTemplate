#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "LayerRenderer.h"
#include "Style.h"

namespace dcs::ui {

class DcsPanel : public juce::Component {
public:
    explicit DcsPanel(const LayerStyle& initialStyle = {}) : style(initialStyle)
    {
        setInterceptsMouseClicks(false, false); // Click-through panel by default
    }

    void setStyle(const LayerStyle& newStyle)
    {
        style = newStyle;
        rebuildCache();
        repaint();
    }

    void resized() override { rebuildCache(); }

    void paint(juce::Graphics& g) override
    {
        if (cachedImage.isValid())
            g.drawImage(cachedImage, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    }

private:
    LayerStyle style;
    juce::Image cachedImage;

    void rebuildCache()
    {
        if (getWidth() > 0 && getHeight() > 0)
        {
            float scale = 1.0f;
            if (auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds()))
                scale = static_cast<float>(display->scale);

            cachedImage = renderLayerToImage(style, getWidth(), getHeight(), scale);
        }
    }
};

} // namespace dcs::ui
