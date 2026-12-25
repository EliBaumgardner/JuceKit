export module JuceKit.Core:CanvasTree;

import "JuceKit/JuceProcessor.h";
import std;

import :Edit;

/*
    CanvasTree reads and edits a document's saved nodes and arrows. The document stores nodes in a
    tree, but its arrows can lead back to an earlier node. reach remembers each node it has
    already followed. Even a path from A to B and back to A then ends after visiting both nodes.
*/

export namespace JuceKit
{

namespace CanvasTree
{

int idOf(const juce::ValueTree& nodeOrArrow);

juce::Point<int> positionOf(const juce::ValueTree& node);
juce::Point<int> tipOf     (const juce::ValueTree& danglingArrow);

juce::ValueTree arrowsOf        (const juce::ValueTree& node);
juce::ValueTree danglingArrowsOf(const juce::ValueTree& node);
juce::ValueTree startOf         (const juce::ValueTree& arrow);

juce::ValueTree withId (const juce::ValueTree& nodesOrArrows, int id);
juce::ValueTree arrowTo(const juce::ValueTree& node, int targetId);

std::vector<int> idsIn    (const juce::ValueTree& nodesOrArrows);
std::vector<int> targetsOf(const juce::ValueTree& node);

std::vector<int> reach(const std::vector<int>& startIds, const std::function<std::vector<int>(int)>& nextIds);

void setId      (juce::ValueTree nodeOrArrow, int id, Edit edit);
void setPosition(juce::ValueTree node, juce::Point<int> position, Edit edit);
void setTip     (juce::ValueTree danglingArrow, juce::Point<int> tip, Edit edit);

void addDanglingArrow(juce::ValueTree node, const juce::ValueTree& danglingArrow, Edit edit);

}

}
