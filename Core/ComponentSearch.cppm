export module JuceKit.Core:ComponentSearch;

import "JuceKit/JuceInterface.h";
import std;

/*
    findComponent searches a window or panel and its children for a control of the requested type.
    Tests can interact with a nested button without adding a public method just to retrieve it.
    When several buttons share a type, a condition can identify the intended one. No match returns
    nullptr.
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
