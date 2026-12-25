export module JuceKit.Core:IconLibrary;

import std;

import :Icon;

/*
    IconLibrary loads the shapes for shared icons from SVG files once. Buttons can choose an icon
    before they belong to a window because those shapes do not depend on the window's colours.
    CustomLookAndFeel supplies the colours when it draws the button.
*/

export namespace KitUI
{

class IconLibrary
{
public:

    IconLibrary();

    static const IconLibrary& get();

    Icon add;
    Icon arrow;
    Icon brush;
    Icon chevronDown;
    Icon chevronLeft;
    Icon chevronRight;
    Icon chevronUp;
    Icon circle;
    Icon close;
    Icon code;
    Icon dashedBox;
    Icon eraser;
    Icon eye;
    Icon fork;
    Icon hostNode;
    Icon import;
    Icon link;
    Icon marker;
    Icon metronome;
    Icon more;
    Icon outline;
    Icon pause;
    Icon pencil;
    Icon play;
    Icon quaver;
    Icon redo;
    Icon reload;
    Icon remove;
    Icon reset;
    Icon ringDot;
    Icon roundedSquare;
    Icon route;
    Icon save;
    Icon search;
    Icon settings;
    Icon sidebar;
    Icon skipBack;
    Icon terminal;
    Icon triangle;
    Icon undo;
    Icon upload;
    Icon wave;
};

}
