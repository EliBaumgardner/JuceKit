export module JuceKit.Core:ComponentSearch;

import "JuceKit/JuceInterface.h";
import std;

/*
    The findComponent search locates a control inside a nested JUCE view by type and, when needed,
    by a condition that distinguishes it from similar controls. Tests can reach a button through its
    window without requiring each intermediate panel to expose it.
*/

export namespace KitUI
{

template <typename ComponentType>
ComponentType* findComponent(juce::Component& root, const std::function<bool(ComponentType&)>& matches = nullptr)
{
    ComponentType* const candidate = dynamic_cast<ComponentType*>(&root);

    if (candidate != nullptr && (matches == nullptr || matches(*candidate))) {
        return candidate;
    }

    for (juce::Component* const child : root.getChildren()) {
        if (ComponentType* const found = findComponent<ComponentType>(*child, matches)) {
            return found;
        }
    }

    return nullptr;
}

}
