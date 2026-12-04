#pragma once
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Style.h"

namespace dcs::ui {

// 1. Geometry Builder: Turns a ShapeMask into a crisp juce::Path
inline juce::Path buildMaskPath(const ShapeMask& mask, juce::Rectangle<float> bounds)
{
    juce::Path path;
    const float w = bounds.getWidth() * mask.sizeScale;
    const float h = bounds.getHeight() * mask.sizeScale;
    auto area = bounds.withSizeKeepingCentre(w, h);

    if (mask.type == ShapeType::RoundedRect)
    {
        path.addRoundedRectangle(area, mask.cornerRadius);
        return path;
    }

    if (mask.type == ShapeType::Circle || mask.dentCount <= 0)
    {
        path.addEllipse(area);
        return path;
    }

    // ShapeType::GearDented (Control Creator fluted / scalloped perimeter)
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    const float outerR = juce::jmin(w, h) * 0.5f;
    const float innerR = outerR * (1.0f - juce::jlimit(0.0f, 0.45f, mask.dentSize));
    const int dents = juce::jlimit(3, 64, mask.dentCount);
    const float twoPi = juce::MathConstants<float>::twoPi;
    const float sharpness = juce::jlimit(0.35f, 3.0f, 1.0f + mask.dentGap * 2.0f);

    const int totalSteps = dents * 12; // Smooth curve resolution around every scallop
    for (int i = 0; i <= totalSteps; ++i)
    {
        const float angle = (static_cast<float>(i) / static_cast<float>(totalSteps)) * twoPi - juce::MathConstants<float>::halfPi;
        const float wave  = 0.5f * (1.0f + std::cos(angle * static_cast<float>(dents)));
        const float scoop = std::pow(wave, sharpness);
        const float r     = outerR - (outerR - innerR) * scoop;


        const float px = cx + std::cos(angle) * r;
        const float py = cy + std::sin(angle) * r;
        if (i == 0) path.startNewSubPath(px, py);
        else        path.lineTo(px, py);
    }
    path.closeSubPath();
    return path;
}

// 2. Procedural Texture Overlay (cached inside the layer image)
inline void drawProceduralTexture(juce::Graphics& g, juce::Rectangle<float> area,
                                  TextureMode mode, float amount)
{
    if (mode == TextureMode::None || amount <= 0.001f)
        return;

    const float alpha = juce::jlimit(0.0f, 0.35f, amount);

    if (mode == TextureMode::Scanlines)
    {
        g.setColour(juce::Colours::black.withAlpha(alpha));
        for (float y = area.getY(); y < area.getBottom(); y += 3.0f)
            g.fillRect(area.getX(), y, area.getWidth(), 1.0f);
    }
    else if (mode == TextureMode::DotGrid)
    {
        g.setColour(juce::Colours::white.withAlpha(alpha));
        for (float y = area.getY() + 3.0f; y < area.getBottom(); y += 6.0f)
            for (float x = area.getX() + 3.0f; x < area.getRight(); x += 6.0f)
                g.fillRect(x, y, 1.0f, 1.0f);
    }
    else if (mode == TextureMode::BrushedMetal)
    {
        juce::Random rng(42);
        const int streakCount = static_cast<int>(area.getWidth() * area.getHeight() * 0.06f);
        for (int i = 0; i < streakCount; ++i)
        {
            const float len = area.getWidth() * (0.35f + rng.nextFloat() * 0.75f);
            const float sx  = area.getX() + rng.nextFloat() * (area.getWidth() - len * 0.5f) - len * 0.25f;
            const float sy  = area.getY() + rng.nextFloat() * area.getHeight();
            g.setColour((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                            .withAlpha(alpha * 0.35f * rng.nextFloat()));
            g.fillRect(sx, sy, len, 0.5f); // 0.5px hairline!
        }

        // Pass 2: Short fine micro-scratches (8%..30% width) for silky depth
        for (int i = 0; i < streakCount * 2; ++i)
        {
            const float len = area.getWidth() * (0.08f + rng.nextFloat() * 0.22f);
            const float sx  = area.getX() + rng.nextFloat() * area.getWidth() - len * 0.5f;
            const float sy  = area.getY() + rng.nextFloat() * area.getHeight();
            g.setColour((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                            .withAlpha(alpha * 0.35f * rng.nextFloat()));
            g.fillRect(sx, sy, len, 0.5f);
        }
    }
    else if (mode == TextureMode::FineNoise)
    {
        juce::Random rng(1337);
        for (int i = 0; i < static_cast<int>(area.getWidth() * area.getHeight() * 0.08f); ++i)
        {
            const float nx = area.getX() + rng.nextFloat() * area.getWidth();
            const float ny = area.getY() + rng.nextFloat() * area.getHeight();
            g.setColour((rng.nextBool() ? juce::Colours::white : juce::Colours::black)
                            .withAlpha(alpha * 0.8f));
            g.fillRect(nx, ny, 1.0f, 1.0f);
        }
    }
}

// 3. Master Layer Baker: Renders a LayerStyle into a cached HiDPI juce::Image!
inline juce::Image renderLayerToImage(const LayerStyle& style, int width, int height, float scaleFactor = 1.0f)
{
    const int pxW = juce::jmax(1, juce::roundToInt(static_cast<float>(width) * scaleFactor));
    const int pxH = juce::jmax(1, juce::roundToInt(static_cast<float>(height) * scaleFactor));

    juce::Image img(juce::Image::ARGB, pxW, pxH, true);
    juce::Graphics g(img);
    g.addTransform(juce::AffineTransform::scale(scaleFactor));

    const float pad = style.dropShadowBlur + 4.0f;
    const auto fullBounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height));
    const auto shapeBounds = fullBounds.reduced(pad);
    if (shapeBounds.isEmpty())
        return img;

    const juce::Path maskPath = buildMaskPath(style.mask, shapeBounds);

    // A. Outer Drop Shadow
    if (style.dropShadowBlur > 0.0f && style.dropShadow.getAlpha() > 0)
    {
        juce::DropShadow shadow(style.dropShadow,
                                juce::roundToInt(style.dropShadowBlur),
                                { 0, juce::roundToInt(style.dropShadowOffsetY) });
        shadow.drawForPath(g, maskPath);
    }

    // Clip all interior layers (gradient, texture, spotlights, vignette, bevels) to the shape mask!
    g.saveState();
    g.reduceClipRegion(maskPath);

    // B. Base Fill / Gradient
    if (style.gradient == GradientMode::Solid)
    {
        g.setColour(style.colorTop);
        g.fillPath(maskPath);
    }
    else if (style.gradient == GradientMode::LinearVertical)
    {
        g.setGradientFill(juce::ColourGradient(style.colorTop, 0.0f, shapeBounds.getY(),
                                               style.colorBottom, 0.0f, shapeBounds.getBottom(), false));
        g.fillPath(maskPath);
    }
    else if (style.gradient == GradientMode::LinearDiagonal)
    {
        g.setGradientFill(juce::ColourGradient(style.colorTop, shapeBounds.getTopLeft(),
                                               style.colorBottom, shapeBounds.getBottomRight(), false));
        g.fillPath(maskPath);
    }
    else if (style.gradient == GradientMode::Radial)
    {
        const auto c = shapeBounds.getCentre();
        const float r = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * 0.55f;
        g.setGradientFill(juce::ColourGradient(style.colorTop, c.x, c.y,
                                               style.colorBottom, c.x + r, c.y, true));
        g.fillPath(maskPath);
    }
    else if (style.gradient == GradientMode::ConicChrome)
    {
        // Radial base + opposing metallic light wedges (like Control Creator's GearChrome cap!)
        g.setColour(style.colorBottom);
        g.fillPath(maskPath);

        const auto c = shapeBounds.getCentre();
        const float r = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * 0.6f;
        juce::ColourGradient sheen(style.colorTop, c.x - r * 0.6f, c.y - r * 0.6f,
                                   style.colorBottom.withAlpha(0.0f), c.x + r * 0.4f, c.y + r * 0.4f, true);
        g.setGradientFill(sheen);
        g.fillPath(maskPath);
    }
    else if (style.gradient == GradientMode::GlassHorizon)
    {
        g.setColour(style.colorBottom);
        g.fillPath(maskPath);

        const float w = shapeBounds.getWidth();
        const float h = shapeBounds.getHeight();
        juce::Path glassCap;

        if (style.glassCurve <= 0.001f)
        {
            // Flat horizon with rounded side corners matching the panel's cornerRadius!
            glassCap.addRoundedRectangle(shapeBounds.withHeight(h * 0.5f), style.mask.cornerRadius);
        }
        else
        {
            // Gentle downward bulge controlled by glassCurve (0..1)
            const float bulge = juce::jlimit(0.0f, 1.0f, style.glassCurve) * (h * 0.22f);
            glassCap.startNewSubPath(shapeBounds.getX(), shapeBounds.getY());
            glassCap.lineTo(shapeBounds.getRight(), shapeBounds.getY());
            glassCap.lineTo(shapeBounds.getRight(), shapeBounds.getCentreY() - bulge * 0.5f);
            glassCap.quadraticTo(shapeBounds.getCentreX(), shapeBounds.getCentreY() + bulge,
                                 shapeBounds.getX(), shapeBounds.getCentreY() - bulge * 0.5f);
            glassCap.closeSubPath();
        }

        g.saveState();
        g.reduceClipRegion(glassCap);
        g.setGradientFill(juce::ColourGradient(style.colorTop, 0.0f, shapeBounds.getY(),
                                               style.bevelTop, 0.0f, shapeBounds.getCentreY(), false));
        g.fillPath(maskPath);
        g.restoreState();
    }

    // C. Procedural Texture
    drawProceduralTexture(g, shapeBounds, style.texture, style.textureAmount);

    // D. Spotlights (up to 2 glowing light sources)
    for (const auto* spot : { &style.light1, &style.light2 })
    {
        if (!spot->enabled || spot->intensity <= 0.001f)
            continue;

        const float sx = shapeBounds.getX() + spot->normX * shapeBounds.getWidth();
        const float sy = shapeBounds.getY() + spot->normY * shapeBounds.getHeight();
        const float sr = juce::jmax(shapeBounds.getWidth(), shapeBounds.getHeight()) * spot->radius;

        juce::ColourGradient lightGrad(spot->color.withAlpha(juce::jlimit(0.0f, 1.0f, spot->intensity)),
                                       sx, sy,
                                       spot->color.withAlpha(0.0f),
                                       sx + sr, sy, true);
        g.setGradientFill(lightGrad);
        g.fillPath(maskPath);
    }

    
    // E. Edge Vignette (Elliptical falloff hugging shapeBounds at any aspect ratio)
    if (style.vignetteAmount > 0.001f)
    {
        const float rx = shapeBounds.getWidth()  * 0.52f;
        const float ry = shapeBounds.getHeight() * 0.52f;
        const auto edgeCol = juce::Colours::black.withAlpha(juce::jlimit(0.0f, 0.85f, style.vignetteAmount));

        juce::ColourGradient vig(juce::Colours::transparentBlack, 0.0f, 0.0f,
                                 edgeCol, 1.0f, 0.0f, true);

        juce::FillType fill(vig);
        fill.transform = juce::AffineTransform::scale(rx, ry)
                             .translated(shapeBounds.getCentreX(), shapeBounds.getCentreY());

        g.setGradientFill(vig);
        g.fillPath(maskPath);
    }

    // F. Inner Recessed Shadow / Rim Bevel
    if (style.innerShadowDepth > 0.0f)
    {
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.strokePath(maskPath, juce::PathStrokeType(style.innerShadowDepth));
    }

    g.restoreState();

    // G. Crisp Outer Border
    if (style.borderWidth > 0.0f && style.borderColor.getAlpha() > 0)
    {
        g.setColour(style.borderColor);
        g.strokePath(maskPath, juce::PathStrokeType(style.borderWidth));
    }

    return img;
}

} // namespace dcs::ui
