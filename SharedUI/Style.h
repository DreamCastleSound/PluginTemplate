#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace dcs::ui {

enum class ShapeType    { RoundedRect, Circle, GearDented };
enum class GradientMode { Solid, LinearVertical, LinearDiagonal, Radial, ConicChrome, GlassHorizon };
enum class TextureMode  { None, FineNoise, BrushedMetal, Scanlines, DotGrid };
enum class RailStyle    { None, Arc, RulerIn, RulerOut };
enum class PointerStyle { None, Dot, Line, Notch };

struct ShapeMask {
    ShapeType type     = ShapeType::RoundedRect;
    float sizeScale    = 1.0f;  // e.g., 1.0 = full bounds, 0.80 = Gear, 0.90 = Cap
    float cornerRadius = 6.0f;  // Used when type == RoundedRect
    int dentCount      = 0;     // Number of flutes/dents (e.g., 7, 12, 16)
    float dentGap      = 0.0f;  // Spacing between dents (-0.2 to 0.5)
    float dentSize     = 0.08f; // Depth of each dent (0.0 to 0.35)
};

struct LightSpot {
    bool enabled      = false;
    float normX       = 0.25f;
    float normY       = 0.15f;
    float radius      = 0.65f;
    float intensity   = 0.25f;
    juce::Colour color { 0xffffffff };
};

// Universal Control Creator Material Layer (used for Panels, Buttons, Skirts, Crowns, Caps!)
struct LayerStyle {
    ShapeMask mask;

    // Border & Shadows
    float borderWidth        = 1.0f;
    juce::Colour borderColor { 0xff2e3440 };
    juce::Colour dropShadow  { 0x77000000 };
    float dropShadowBlur     = 8.0f;
    float dropShadowOffsetY  = 3.0f;
    float innerShadowDepth   = 0.0f;

    // Fill, Gradients & Bevels
    GradientMode gradient    = GradientMode::LinearVertical;
    float glassCurve         = 0.0f; // 0.0 = flat, 1.0 = downward elipse (round glass objects)   
    juce::Colour colorTop    { 0xff3f484d };
    juce::Colour colorBottom { 0xff23282c };
    juce::Colour bevelTop    { 0x28ffffff };
    juce::Colour bevelBottom { 0x55000000 };

    // Texture & Vignette
    TextureMode texture      = TextureMode::None;
    float textureAmount      = 0.06f;
    float vignetteAmount     = 0.0f;

    // Spotlights (up to 2 glowing light sources)
    LightSpot light1 { true,  0.25f, 0.15f, 0.70f, 0.15f, juce::Colour(0xffffffff) };
    LightSpot light2 { false, 0.80f, 0.85f, 0.55f, 0.20f, juce::Colour(0xffffa830) };
};

// Knob = Rail/Ruler + 3 Stacked Material Layers (Base Skirt + Fluted Crown + Top Cap) + Pointer
struct KnobStyle {
    // 1. Outer Rail & Tick Ruler
    RailStyle railStyle      = RailStyle::RulerIn;
    juce::Colour railColor   { 0xff282828 };
    juce::Colour fillColor   { 0xffffa830 }; // Active sweep / LED color
    bool fillRail            = true;
    bool fillRuler           = false;
    int bigSteps             = 4;
    int smallSteps           = 8;

    // 2. Three Composable Material Layers
    LayerStyle skirt; // Base ring / shadow collar
    LayerStyle crown; // Fluted / dented gear grip
    LayerStyle cap;   // Inner brushed-chrome / glossy top cap

    // 3. Indicator Pointer
    PointerStyle pointer     = PointerStyle::Dot;
    bool pointerOnCap        = true;
    float pointerDentSize    = 0.0f;
};

struct ButtonStyle {
    LayerStyle offBody;
    LayerStyle onBody;
    bool interactive         = true; // false = unclickable Patcher background panel!
    juce::Colour textOff     { 0xffcbd5e1 };
    juce::Colour textOn      { 0xffffffff };
};

} // namespace dcs::ui
