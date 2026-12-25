export module JuceKit.Core:IconLibrary;

import std;

import :Icon;

/*
    IconLibrary gives KitUI controls a shared set of shapes loaded from the bundled SVG icons. A
    button can choose its icon before joining a window because the look-and-feel supplies the
    colours later, when it draws the button.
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
