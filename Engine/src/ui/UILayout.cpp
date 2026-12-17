#include "ui/UILayout.hpp"

#include <algorithm>

using namespace DTEngine;

void UILayout::PushRoot(Kind kind, const Rect& area)
{
    Group root;
    root.kind = kind;
    root.horizontal = false;
    root.origin = Vector2(area.x, area.y);
    root.definedWidth = area.width;
    root.definedHeight = area.height;

    stack.push_back(root);
}

void UILayout::BeginGroup(bool horizontal, float width, float height, float spacing)
{
    // Copied: push_back below may move the parent
    const Group parent = stack.back();
    float gap = parent.itemCount > 0 ? spacing : 0.0f;

    Group group;
    group.kind = Kind::Group;
    group.horizontal = horizontal;
    group.origin = NextPosition(parent, gap);
    group.fixedWidth = width;
    group.fixedHeight = height;
    group.startGap = gap;

    // Inherits the width of a vertical parent (full width, like its items).
    // Inside a horizontal parent there's no width to inherit: a vertical
    // group there is as wide as its content, unless given a width
    if (width >= 0.0f)
        group.definedWidth = width;
    else if (!parent.horizontal)
        group.definedWidth = parent.definedWidth;

    // Only percentages read it, so it's simply passed down
    group.definedHeight = height >= 0.0f ? height : parent.definedHeight;

    stack.push_back(group);
}

void UILayout::EndGroup()
{
    Group group = stack.back();
    stack.pop_back();

    float width = group.content.x;
    if (group.fixedWidth >= 0.0f)
        width = group.fixedWidth;
    else if (!group.horizontal && group.definedWidth >= 0.0f)
        width = group.definedWidth;

    float height = group.fixedHeight >= 0.0f ? group.fixedHeight : group.content.y;

    // The gap was already paid when the group opened at the parent's cursor
    Advance(stack.back(), group.startGap, Vector2(width, height));
}

bool UILayout::HasArea() const
{
    return CountOpen(Kind::Area) > 0;
}

std::size_t UILayout::PopArea()
{
    std::size_t groups = 0;

    while (!stack.empty()) {
        Kind kind = stack.back().kind;
        stack.pop_back();

        if (kind == Kind::Area)
            break;
        if (kind == Kind::Group)
            groups++;
    }

    return groups;
}

std::size_t UILayout::PopTo(std::size_t size)
{
    std::size_t groups = 0;

    while (stack.size() > size) {
        if (stack.back().kind == Kind::Group)
            groups++;
        stack.pop_back();
    }

    return groups;
}

Vector2 UILayout::GetAvailableSize() const
{
    const Group& group = stack.back();
    return Vector2(group.definedWidth, group.definedHeight);
}

std::size_t UILayout::CountOpen(Kind kind) const
{
    return (std::size_t)std::count_if(stack.begin(), stack.end(),
                                      [kind](const Group& group) { return group.kind == kind; });
}

Rect UILayout::Next(const Vector2& content, float width, float height, float spacing)
{
    Group& group = stack.back();
    float gap = group.itemCount > 0 ? spacing : 0.0f;

    // Items of a vertical group take its whole width, like in Unity
    float itemWidth = content.x;
    if (width >= 0.0f)
        itemWidth = width;
    else if (!group.horizontal && group.definedWidth >= 0.0f)
        itemWidth = group.definedWidth;

    float itemHeight = height >= 0.0f ? height : content.y;

    Vector2 position = NextPosition(group, gap);
    Advance(group, gap, Vector2(itemWidth, itemHeight));

    return Rect { position.x, position.y, itemWidth, itemHeight };
}

void UILayout::Space(float pixels)
{
    // Not an item: the spacing before the next item still applies
    Group& group = stack.back();
    group.cursor += pixels;

    if (group.horizontal)
        group.content.x = std::max(group.content.x, group.cursor);
    else
        group.content.y = std::max(group.content.y, group.cursor);
}

Vector2 UILayout::NextPosition(const Group& group, float gap)
{
    if (group.horizontal)
        return Vector2(group.origin.x + group.cursor + gap, group.origin.y);

    return Vector2(group.origin.x, group.origin.y + group.cursor + gap);
}

void UILayout::Advance(Group& group, float gap, const Vector2& size)
{
    // Sum along the group's axis, maximum across it
    if (group.horizontal) {
        group.cursor += gap + size.x;
        group.content.x = std::max(group.content.x, group.cursor);
        group.content.y = std::max(group.content.y, size.y);
    }
    else {
        group.cursor += gap + size.y;
        group.content.y = std::max(group.content.y, group.cursor);
        group.content.x = std::max(group.content.x, size.x);
    }

    group.itemCount++;
}
