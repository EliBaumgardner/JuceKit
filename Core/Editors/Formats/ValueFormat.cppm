export module JuceKit.Core:ValueFormat;

import "JuceKit/JuceInterface.h";
import std;

/*
    ValueFormat converts stored values to text and reads back what the user types. TextPurpose
    distinguishes text shown on screen from text being edited. For example, a duration can display
    as 250 ms but open for editing as 250, so the user can replace the number without typing the
    unit.
*/

export namespace KitUI
{

struct InputRestrictions
{
    int          maxLength = 4;
    juce::String allowedCharacters { "0123456789" };
};

struct ValueBinding
{
    const juce::Value&              primary;
    const std::vector<juce::Value>& secondaries;
};

struct ParsedValue
{
    juce::var              primary;
    std::vector<juce::var> secondaries;
};

enum class TextPurpose : uint8_t { Display, Editing };

class ValueFormat
{
public:

    virtual ~ValueFormat() = default;

    virtual InputRestrictions restrictions() const = 0;
    virtual juce::String      text (const ValueBinding& binding, TextPurpose purpose) const = 0;
    virtual ParsedValue       parse(const ValueBinding& binding, const juce::String& enteredText) const = 0;

    static constexpr int editableDecimalPlaces = 2;

    std::vector<juce::Identifier> extraProperties;

    juce::String suffix;

    double minimum       = 0.0;
    double maximum       = static_cast<double>(std::numeric_limits<int>::max());
    int    decimalPlaces = 0;
};

struct NumberRange
{
    double minimum        = 0.0;
    double maximum        = 0.0;
    double displayDivisor = 1.0;

    int decimalPlaces = 0;

    juce::String prefix {};
    juce::String suffix {};

    bool showsPositiveSign  = false;
    bool keepsTrailingZeros = false;
};

class NumberFormat : public ValueFormat
{
public:

    explicit NumberFormat(const NumberRange& range);
    NumberFormat(double lowest, double highest, int places = 0);

    InputRestrictions restrictions() const override;
    juce::String      text (const ValueBinding& binding, TextPurpose purpose) const override;
    ParsedValue       parse(const ValueBinding& binding, const juce::String& enteredText) const override;

    juce::String prefix;

    double displayDivisor = 1.0;

    bool showsPositiveSign  = false;
    bool keepsTrailingZeros = false;
};

class PitchFormat : public NumberFormat
{
public:

    PitchFormat();

    InputRestrictions restrictions() const override;
    juce::String      text (const ValueBinding& binding, TextPurpose purpose) const override;
    ParsedValue       parse(const ValueBinding& binding, const juce::String& enteredText) const override;

    static constexpr int lowestPitch  = 0;
    static constexpr int highestPitch = 127;
};

class GreekLetterFormat : public NumberFormat
{
public:

    GreekLetterFormat();

    juce::String text(const ValueBinding& binding, TextPurpose purpose) const override;
};

class DualIntFormat : public NumberFormat
{
public:

    DualIntFormat(double lowest, double highest, const juce::Identifier& secondaryPropertyID);

    InputRestrictions restrictions() const override;
    juce::String      text (const ValueBinding& binding, TextPurpose purpose) const override;
    ParsedValue       parse(const ValueBinding& binding, const juce::String& enteredText) const override;
};


class TextFormat : public ValueFormat
{
public:

    TextFormat(int longestText, const juce::String& characters);

    InputRestrictions restrictions() const override;
    juce::String      text (const ValueBinding& binding, TextPurpose purpose) const override;
    ParsedValue       parse(const ValueBinding& binding, const juce::String& enteredText) const override;

    static constexpr int      labelTextLength = 64;
    static const juce::String labelCharacters;

    int maxLength;

    juce::String allowedCharacters;

    bool trimsWhitespace  = true;
    bool rejectsEmptyText = false;
};

}
