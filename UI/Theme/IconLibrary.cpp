#include "IconLibrary.h"
#include "JuceKitUIIcons.h"

#include <juce_gui_extra/juce_gui_extra.h>

namespace JuceKitUI
{

static juce::Path loadGlyph(const char* svgData, int svgSize)
{
    const std::unique_ptr<juce::Drawable> svg = juce::Drawable::createFromImageData(svgData, static_cast<size_t>(svgSize));

    juce::Path glyph;

    for (juce::Component* shape : svg->getChildren()) {
        glyph.addPath(static_cast<juce::DrawablePath*>(shape)->getPath());
    }

    return glyph;
}

static Icon makeSelectableOutline(const juce::Path& glyph)
{
    Icon icon;

    icon.layers         = { { glyph, GlyphPaint::Stroked } };
    icon.selectedLayers = { { glyph, GlyphPaint::Tinted }, { glyph, GlyphPaint::Stroked } };

    return icon;
}

IconLibrary::IconLibrary()
{
    const juce::Path circleGlyph        = loadGlyph(JuceKitUIIcons::Circle_svg, JuceKitUIIcons::Circle_svgSize);
    const juce::Path hostNodeGlyph      = loadGlyph(JuceKitUIIcons::CircledH_svg, JuceKitUIIcons::CircledH_svgSize);
    const juce::Path roundedSquareGlyph = loadGlyph(JuceKitUIIcons::RoundedSquare_svg, JuceKitUIIcons::RoundedSquare_svgSize);
    const juce::Path triangleGlyph      = loadGlyph(JuceKitUIIcons::Triangle_svg, JuceKitUIIcons::Triangle_svgSize);
    const juce::Path brushTipGlyph      = loadGlyph(JuceKitUIIcons::BrushTip_svg, JuceKitUIIcons::BrushTip_svgSize);

    add          .layers = { { loadGlyph(JuceKitUIIcons::Add_svg, JuceKitUIIcons::Add_svgSize), GlyphPaint::Stroked } };
    arrow        .layers = { { loadGlyph(JuceKitUIIcons::Arrow_svg, JuceKitUIIcons::Arrow_svgSize), GlyphPaint::Stroked } };
    chevronDown  .layers = { { loadGlyph(JuceKitUIIcons::ChevronDown_svg, JuceKitUIIcons::ChevronDown_svgSize), GlyphPaint::Stroked } };
    chevronLeft  .layers = { { loadGlyph(JuceKitUIIcons::ChevronLeft_svg, JuceKitUIIcons::ChevronLeft_svgSize), GlyphPaint::Stroked } };
    chevronRight .layers = { { loadGlyph(JuceKitUIIcons::ChevronRight_svg, JuceKitUIIcons::ChevronRight_svgSize), GlyphPaint::Stroked } };
    chevronUp    .layers = { { loadGlyph(JuceKitUIIcons::ChevronUp_svg, JuceKitUIIcons::ChevronUp_svgSize), GlyphPaint::Stroked } };
    close        .layers = { { loadGlyph(JuceKitUIIcons::Close_svg, JuceKitUIIcons::Close_svgSize), GlyphPaint::Stroked } };
    code         .layers = { { loadGlyph(JuceKitUIIcons::Code_svg, JuceKitUIIcons::Code_svgSize), GlyphPaint::Stroked } };
    eraser       .layers = { { loadGlyph(JuceKitUIIcons::Eraser_svg, JuceKitUIIcons::Eraser_svgSize), GlyphPaint::Stroked } };
    eye          .layers = { { loadGlyph(JuceKitUIIcons::Eye_svg, JuceKitUIIcons::Eye_svgSize), GlyphPaint::Stroked } };
    fork         .layers = { { loadGlyph(JuceKitUIIcons::Fork_svg, JuceKitUIIcons::Fork_svgSize), GlyphPaint::Stroked } };
    import       .layers = { { loadGlyph(JuceKitUIIcons::Import_svg, JuceKitUIIcons::Import_svgSize), GlyphPaint::Stroked } };
    link         .layers = { { loadGlyph(JuceKitUIIcons::Link_svg, JuceKitUIIcons::Link_svgSize), GlyphPaint::Stroked } };
    metronome    .layers = { { loadGlyph(JuceKitUIIcons::Metronome_svg, JuceKitUIIcons::Metronome_svgSize), GlyphPaint::Stroked } };
    more         .layers = { { loadGlyph(JuceKitUIIcons::More_svg, JuceKitUIIcons::More_svgSize), GlyphPaint::Stroked } };
    outline      .layers = { { loadGlyph(JuceKitUIIcons::Outline_svg, JuceKitUIIcons::Outline_svgSize), GlyphPaint::Stroked } };
    pencil       .layers = { { loadGlyph(JuceKitUIIcons::Pencil_svg, JuceKitUIIcons::Pencil_svgSize), GlyphPaint::Stroked } };
    redo         .layers = { { loadGlyph(JuceKitUIIcons::Redo_svg, JuceKitUIIcons::Redo_svgSize), GlyphPaint::Stroked } };
    reload       .layers = { { loadGlyph(JuceKitUIIcons::Reload_svg, JuceKitUIIcons::Reload_svgSize), GlyphPaint::Stroked } };
    remove       .layers = { { loadGlyph(JuceKitUIIcons::Remove_svg, JuceKitUIIcons::Remove_svgSize), GlyphPaint::Stroked } };
    reset        .layers = { { loadGlyph(JuceKitUIIcons::Reset_svg, JuceKitUIIcons::Reset_svgSize), GlyphPaint::Stroked } };
    route        .layers = { { loadGlyph(JuceKitUIIcons::Route_svg, JuceKitUIIcons::Route_svgSize), GlyphPaint::Stroked } };
    save         .layers = { { loadGlyph(JuceKitUIIcons::Save_svg, JuceKitUIIcons::Save_svgSize), GlyphPaint::Stroked } };
    search       .layers = { { loadGlyph(JuceKitUIIcons::Search_svg, JuceKitUIIcons::Search_svgSize), GlyphPaint::Stroked } };
    settings     .layers = { { loadGlyph(JuceKitUIIcons::Settings_svg, JuceKitUIIcons::Settings_svgSize), GlyphPaint::Stroked } };
    sidebar      .layers = { { loadGlyph(JuceKitUIIcons::Sidebar_svg, JuceKitUIIcons::Sidebar_svgSize), GlyphPaint::Stroked } };
    terminal     .layers = { { loadGlyph(JuceKitUIIcons::Terminal_svg, JuceKitUIIcons::Terminal_svgSize), GlyphPaint::Stroked } };
    undo         .layers ={ { loadGlyph(JuceKitUIIcons::Undo_svg, JuceKitUIIcons::Undo_svgSize), GlyphPaint::Stroked } };
    upload       .layers = { { loadGlyph(JuceKitUIIcons::Upload_svg, JuceKitUIIcons::Upload_svgSize), GlyphPaint::Stroked } };
    wave         .layers = { { loadGlyph(JuceKitUIIcons::Wave_svg, JuceKitUIIcons::Wave_svgSize), GlyphPaint::Stroked } };

    ringDot.layers = { { loadGlyph(JuceKitUIIcons::Ring_svg, JuceKitUIIcons::Ring_svgSize), GlyphPaint::Stroked },
                       { loadGlyph(JuceKitUIIcons::Dot_svg, JuceKitUIIcons::Dot_svgSize), GlyphPaint::Filled } };

    skipBack.layers = { { loadGlyph(JuceKitUIIcons::SkipBar_svg, JuceKitUIIcons::SkipBar_svgSize), GlyphPaint::Stroked },
                        { loadGlyph(JuceKitUIIcons::SkipTriangle_svg, JuceKitUIIcons::SkipTriangle_svgSize), GlyphPaint::Filled } };

    quaver.layers = { { loadGlyph(JuceKitUIIcons::QuaverHead_svg, JuceKitUIIcons::QuaverHead_svgSize), GlyphPaint::Filled },
                      { loadGlyph(JuceKitUIIcons::QuaverStem_svg, JuceKitUIIcons::QuaverStem_svgSize), GlyphPaint::Stroked } };

    dashedBox.layers = { { loadGlyph(JuceKitUIIcons::DashedBox_svg, JuceKitUIIcons::DashedBox_svgSize), GlyphPaint::Dashed },
                         { loadGlyph(JuceKitUIIcons::BoxDots_svg, JuceKitUIIcons::BoxDots_svgSize), GlyphPaint::Filled },
                         { loadGlyph(JuceKitUIIcons::BoxDash_svg, JuceKitUIIcons::BoxDash_svgSize), GlyphPaint::Stroked } };

    brush.layers = { { brushTipGlyph, GlyphPaint::Tinted },
                     { brushTipGlyph, GlyphPaint::Stroked },
                     { loadGlyph(JuceKitUIIcons::BrushHandle_svg, JuceKitUIIcons::BrushHandle_svgSize), GlyphPaint::Stroked } };

    play.layers         = { { loadGlyph(JuceKitUIIcons::Play_svg, JuceKitUIIcons::Play_svgSize), GlyphPaint::Filled } };
    play.selectedLayers = { { loadGlyph(JuceKitUIIcons::Pause_svg, JuceKitUIIcons::Pause_svgSize), GlyphPaint::Filled } };

    pause.layers         = { { loadGlyph(JuceKitUIIcons::Pause_svg, JuceKitUIIcons::Pause_svgSize), GlyphPaint::Filled } };
    pause.selectedLayers = { { loadGlyph(JuceKitUIIcons::Play_svg, JuceKitUIIcons::Play_svgSize), GlyphPaint::Filled } };

    marker.layers = { { loadGlyph(JuceKitUIIcons::Play_svg, JuceKitUIIcons::Play_svgSize), GlyphPaint::Filled } };
    marker.colour = IconColour::Accent;

    circle        = makeSelectableOutline(circleGlyph);
    hostNode      = makeSelectableOutline(hostNodeGlyph);
    roundedSquare = makeSelectableOutline(roundedSquareGlyph);
    triangle      = makeSelectableOutline(triangleGlyph);
}

const IconLibrary& IconLibrary::get()
{
    static const IconLibrary library;

    return library;
}

}
