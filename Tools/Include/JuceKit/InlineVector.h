#pragma once

import std;

/*
    InlineVector keeps a bounded list in storage reserved inside the object. Appending never grows
    that storage and fails when the list fills. Clearing the list makes its slots available for
    reuse without destroying their contents, so the caller cannot rely on a clear to release
    resources held by an element.
*/

namespace JuceKit
{

template <typename Item, std::size_t Capacity>
class InlineVector
{
public:

    constexpr bool push(const Item& item) noexcept [[clang::nonblocking]]
    {
        if (count == Capacity) {
            return false;
        }

        items[count] = item;

        ++count;

        return true;
    }

    constexpr void removeFirst(std::size_t removedCount) noexcept [[clang::nonblocking]]
    {
        const std::size_t removed = std::min(removedCount, count);

        for (std::size_t index = removed; index < count; ++index) {
            items[index - removed] = items[index];
        }

        count -= removed;
    }

    constexpr void removeUnordered(std::size_t index) noexcept [[clang::nonblocking]]
    {
        --count;

        items[index] = items[count];
    }

    constexpr void clear() noexcept [[clang::nonblocking]] { count = 0; }

    [[nodiscard]] constexpr std::size_t size () const noexcept [[clang::nonblocking]] { return count; }
    [[nodiscard]] constexpr bool        empty() const noexcept [[clang::nonblocking]] { return count == 0; }

    [[nodiscard]] constexpr Item*       begin()       noexcept [[clang::nonblocking]] { return items.data(); }
    [[nodiscard]] constexpr const Item* begin() const noexcept [[clang::nonblocking]] { return items.data(); }

    [[nodiscard]] constexpr Item*       end()       noexcept [[clang::nonblocking]] { return items.data() + count; }
    [[nodiscard]] constexpr const Item* end() const noexcept [[clang::nonblocking]] { return items.data() + count; }

    [[nodiscard]] constexpr Item&       operator[](std::size_t index)       noexcept [[clang::nonblocking]] { return items[index]; }
    [[nodiscard]] constexpr const Item& operator[](std::size_t index) const noexcept [[clang::nonblocking]] { return items[index]; }

    static constexpr std::size_t capacity = Capacity;

private:

    std::array<Item, Capacity> items {};

    std::size_t count = 0;
};

}
