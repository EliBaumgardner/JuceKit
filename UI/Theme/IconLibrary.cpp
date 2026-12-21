#include "IconLibrary.h"
#include "KitUIIcons.h"

#include <juce_gui_extra/juce_gui_extra.h>

namespace KitUI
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
    const juce::Path circleGlyph        = loadGlyph(KitUIIcons::Circle_svg, KitUIIcons::Circle_svgSize);
    const juce::Path hostNodeGlyph      = loadGlyph(KitUIIcons::CircledH_svg, KitUIIcons::CircledH_svgSize);
    const juce::Path roundedSquareGlyph = loadGlyph(KitUIIcons::RoundedSquare_svg, KitUIIcons::RoundedSquare_svgSize);
    const juce::Path triangleGlyph      = loadGlyph(KitUIIcons::Triangle_svg, KitUIIcons::Triangle_svgSize);
    const juce::Path brushTipGlyph      = loadGlyph(KitUIIcons::BrushTip_svg, KitUIIcons::BrushTip_svgSize);

    add          .layers = { { loadGlyph(KitUIIcons::Add_svg, KitUIIcons::Add_svgSize), GlyphPaint::Stroked } };
    arrow        .layers = { { loadGlyph(KitUIIcons::Arrow_svg, KitUIIcons::Arrow_svgSize), GlyphPaint::Stroked } };
    chevronDown  .layers = { { loadGlyph(KitUIIcons::ChevronDown_svg, KitUIIcons::ChevronDown_svgSize), GlyphPaint::Stroked } };
    chevronLeft  .layers = { { loadGlyph(KitUIIcons::ChevronLeft_svg, KitUIIcons::ChevronLeft_svgSize), GlyphPaint::Stroked } };
    chevronRight .layers = { { loadGlyph(KitUIIcons::ChevronRight_svg, KitUIIcons::ChevronRight_svgSize), GlyphPaint::Stroked } };
    chevronUp    .layers = { { loadGlyph(KitUIIcons::ChevronUp_svg, KitUIIcons::ChevronUp_svgSize), GlyphPaint::Stroked } };
    close        .layers = { { loadGlyph(KitUIIcons::Close_svg, KitUIIcons::Close_svgSize), GlyphPaint::Stroked } };
    code         .layers = { { loadGlyph(KitUIIcons::Code_svg, KitUIIcons::Code_svgSize), GlyphPaint::Stroked } };
    eraser       .layers = { { loadGlyph(KitUIIcons::Eraser_svg, KitUIIcons::Eraser_svgSize), GlyphPaint::Stroked } };
    eye          .layers = { { loadGlyph(KitUIIcons::Eye_svg, KitUIIcons::Eye_svgSize), GlyphPaint::Stroked } };
    fork         .layers = { { loadGlyph(KitUIIcons::Fork_svg, KitUIIcons::Fork_svgSize), GlyphPaint::Stroked } };
    import       .layers = { { loadGlyph(KitUIIcons::Import_svg, KitUIIcons::Import_svgSize), GlyphPaint::Stroked } };
    link         .layers = { { loadGlyph(KitUIIcons::Link_svg, KitUIIcons::Link_svgSize), GlyphPaint::Stroked } };
    metronome    .layers = { { loadGlyph(KitUIIcons::Metronome_svg, KitUIIcons::Metronome_svgSize), GlyphPaint::Stroked } };
    more         .layers = { { loadGlyph(KitUIIcons::More_svg, KitUIIcons::More_svgSize), GlyphPaint::Stroked } };
    outline      .layers = { { loadGlyph(KitUIIcons::Outline_svg, KitUIIcons::Outline_svgSize), GlyphPaint::Stroked } };
    pencil       .layers = { { loadGlyph(KitUIIcons::Pencil_svg, KitUIIcons::Pencil_svgSize), GlyphPaint::Stroked } };
    redo         .layers = { { loadGlyph(KitUIIcons::Redo_svg, KitUIIcons::Redo_svgSize), GlyphPaint::Stroked } };
    reload       .layers = { { loadGlyph(KitUIIcons::Reload_svg, KitUIIcons::Reload_svgSize), GlyphPaint::Stroked } };
    remove       .layers = { { loadGlyph(KitUIIcons::Remove_svg, KitUIIcons::Remove_svgSize), GlyphPaint::Stroked } };
    reset        .layers = { { loadGlyph(KitUIIcons::Reset_svg, KitUIIcons::Reset_svgSize), GlyphPaint::Stroked } };
    route        .layers = { { loadGlyph(KitUIIcons::Route_svg, KitUIIcons::Route_svgSize), GlyphPaint::Stroked } };
    save         .layers = { { loadGlyph(KitUIIcons::Save_svg, KitUIIcons::Save_svgSize), GlyphPaint::Stroked } };
    search       .layers = { { loadGlyph(KitUIIcons::Search_svg, KitUIIcons::Search_svgSize), GlyphPaint::Stroked } };
    settings     .layers = { { loadGlyph(KitUIIcons::Settings_svg, KitUIIcons::Settings_svgSize), GlyphPaint::Stroked } };
    sidebar      .layers = { { loadGlyph(KitUIIcons::Sidebar_svg, KitUIIcons::Sidebar_svgSize), GlyphPaint::Stroked } };
    terminal     .layers = { { loadGlyph(KitUIIcons::Terminal_svg, KitUIIcons::Terminal_svgSize), GlyphPaint::Stroked } };
    undo         .layers ={ { loadGlyph(KitUIIcons::Undo_svg, KitUIIcons::Undo_svgSize), GlyphPaint::Stroked } };
    upload       .layers = { { loadGlyph(KitUIIcons::Upload_svg, KitUIIcons::Upload_svgSize), GlyphPaint::Stroked } };
    wave         .layers = { { loadGlyph(KitUIIcons::Wave_svg, KitUIIcons::Wave_svgSize), GlyphPaint::Stroked } };

    ringDot.layers = { { loadGlyph(KitUIIcons::Ring_svg, KitUIIcons::Ring_svgSize), GlyphPaint::Stroked },
                       { loadGlyph(KitUIIcons::Dot_svg, KitUIIcons::Dot_svgSize), GlyphPaint::Filled } };

    skipBack.layers = { { loadGlyph(KitUIIcons::SkipBar_svg, KitUIIcons::SkipBar_svgSize), GlyphPaint::Stroked },
                        { loadGlyph(KitUIIcons::SkipTriangle_svg, KitUIIcons::SkipTriangle_svgSize), GlyphPaint::Filled } };

    quaver.layers = { { loadGlyph(KitUIIcons::QuaverHead_svg, KitUIIcons::QuaverHead_svgSize), GlyphPaint::Filled },
                      { loadGlyph(KitUIIcons::QuaverStem_svg, KitUIIcons::QuaverStem_svgSize), GlyphPaint::Stroked } };

    dashedBox.layers = { { loadGlyph(KitUIIcons::DashedBox_svg, KitUIIcons::DashedBox_svgSize), GlyphPaint::Dashed },
                         { loadGlyph(KitUIIcons::BoxDots_svg, KitUIIcons::BoxDots_svgSize), GlyphPaint::Filled },
                         { loadGlyph(KitUIIcons::BoxDash_svg, KitUIIcons::BoxDash_svgSize), GlyphPaint::Stroked } };

    brush.layers = { { brushTipGlyph, GlyphPaint::Tinted },
                     { brushTipGlyph, GlyphPaint::Stroked },
                     { loadGlyph(KitUIIcons::BrushHandle_svg, KitUIIcons::BrushHandle_svgSize), GlyphPaint::Stroked } };

    play.layers         = { { loadGlyph(KitUIIcons::Play_svg, KitUIIcons::Play_svgSize), GlyphPaint::Filled } };
    play.selectedLayers = { { loadGlyph(KitUIIcons::Pause_svg, KitUIIcons::Pause_svgSize), GlyphPaint::Filled } };

    pause.layers         = { { loadGlyph(KitUIIcons::Pause_svg, KitUIIcons::Pause_svgSize), GlyphPaint::Filled } };
    pause.selectedLayers = { { loadGlyph(KitUIIcons::Play_svg, KitUIIcons::Play_svgSize), GlyphPaint::Filled } };

    marker.layers = { { loadGlyph(KitUIIcons::Play_svg, KitUIIcons::Play_svgSize), GlyphPaint::Filled } };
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
