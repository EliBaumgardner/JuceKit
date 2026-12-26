import "JuceKit/JuceInterface.h";
import "JuceKit/Catch2.h";
import JuceKit.Core;

TEST_CASE("a label panel puts its files in the order of the file ids it is given", "[interface][labels]")
{
    KitUI::CustomLookAndFeel lookAndFeel;

    juce::UndoManager undoManager;

    KitUI::LabelPanel panel(undoManager);

    const int panelWidth  = 200;
    const int panelHeight = 400;

    const int kickId  = 7;
    const int snareId = 9;

    const std::array<int, 2> snareFirst { snareId, kickId };

    panel.setLookAndFeel(&lookAndFeel);
    panel.setSize(panelWidth, panelHeight);

    panel.addFileLabel(kickId, "kick");
    panel.addFileLabel(snareId, "snare");

    panel.applyOrder(snareFirst);

    REQUIRE(panel.labels.size() == 2);

    CHECK(panel.labels.front()->fileId == snareId);
    CHECK(panel.labels.back()->fileId == kickId);

    panel.setLookAndFeel(nullptr);
}
