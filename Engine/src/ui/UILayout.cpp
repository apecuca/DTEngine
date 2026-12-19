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

void UILayout::PushMeasuredRoot(float stretchWidth)
{
    Group root;
    root.kind = Kind::Area;
    root.horizontal = false;
    root.origin = Vector2(0.0f, 0.0f);
    root.definedWidth = stretchWidth;
    root.widthIsMeasured = true;
    root.definedHeight = -1.0f;

    stack.push_back(root);
}

void UILayout::BeginGroup(bool horizontal, float width, float height, float spacing, float padding)
{
    // Copied: push_back below may move the parent
    const Group parent = stack.back();
    float gap = parent.itemCount > 0 ? spacing : 0.0f;

    Group group;
    group.kind = Kind::Group;
    group.horizontal = horizontal;
    group.fixedWidth = width;
    group.fixedHeight = height;
    group.startGap = gap;
    group.padding = std::max(0.0f, padding);

    // The contents start inside the padding
    Vector2 outerOrigin = NextPosition(parent, gap);
    group.origin = Vector2(outerOrigin.x + group.padding, outerOrigin.y + group.padding);

    // Inherits the width of a vertical parent (full width, like its items).
    // Inside a horizontal parent there's no width to inherit: a vertical
    // group there is as wide as its content, unless given a width
    float outerWidth = -1.0f;
    if (width >= 0.0f) {
        outerWidth = width;
    }
    else if (!parent.horizontal) {
        outerWidth = parent.definedWidth;
        group.widthIsMeasured = parent.widthIsMeasured;
    }

    // Only percentages read it, so it's simply passed down
    float outerHeight = height >= 0.0f ? height : parent.definedHeight;

    // The sizes above are the group's outside; its items get what's inside the padding
    group.definedWidth = outerWidth >= 0.0f ? std::max(0.0f, outerWidth - 2.0f * group.padding) : -1.0f;
    group.definedHeight = outerHeight >= 0.0f ? std::max(0.0f, outerHeight - 2.0f * group.padding) : -1.0f;

    stack.push_back(group);
}

Rect UILayout::EndGroup()
{
    Group group = stack.back();
    stack.pop_back();

    const float insets = 2.0f * group.padding;

    float width = group.content.x + insets;
    float naturalWidth = group.natural.x + insets;
    if (group.fixedWidth >= 0.0f) {
        width = naturalWidth = group.fixedWidth;
    }
    else if (!group.horizontal && group.definedWidth >= 0.0f) {
        // Stretched to the inherited width; its natural width is still its contents'
        width = group.definedWidth + insets;
    }

    float height = group.content.y + insets;
    float naturalHeight = group.natural.y + insets;
    if (group.fixedHeight >= 0.0f)
        height = naturalHeight = group.fixedHeight;

    // The gap was already paid when the group opened at the parent's cursor
    Advance(stack.back(), group.startGap, Vector2(width, height), Vector2(naturalWidth, naturalHeight));

    return Rect { group.origin.x - group.padding, group.origin.y - group.padding, width, height };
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
    // A measured width depends on the items: a percentage of it would be circular
    const Group& group = stack.back();
    return Vector2(group.widthIsMeasured ? -1.0f : group.definedWidth, group.definedHeight);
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

    // What it would take without the stretch
    float naturalWidth = width >= 0.0f ? width : content.x;

    Vector2 position = NextPosition(group, gap);
    Advance(group, gap, Vector2(itemWidth, itemHeight), Vector2(naturalWidth, itemHeight));

    return Rect { position.x, position.y, itemWidth, itemHeight };
}

void UILayout::Space(float pixels)
{
    // Not an item: the spacing before the next item still applies
    Group& group = stack.back();
    group.cursor += pixels;
    group.naturalCursor += pixels;

    if (group.horizontal) {
        group.content.x = std::max(group.content.x, group.cursor);
        group.natural.x = std::max(group.natural.x, group.naturalCursor);
    }
    else {
        group.content.y = std::max(group.content.y, group.cursor);
        group.natural.y = std::max(group.natural.y, group.naturalCursor);
    }
}

Vector2 UILayout::NextPosition(const Group& group, float gap)
{
    if (group.horizontal)
        return Vector2(group.origin.x + group.cursor + gap, group.origin.y);

    return Vector2(group.origin.x, group.origin.y + group.cursor + gap);
}

void UILayout::Advance(Group& group, float gap, const Vector2& size, const Vector2& naturalSize)
{
    // Sum along the group's axis, maximum across it; the same for the
    // natural sizes, on their own cursor
    if (group.horizontal) {
        group.cursor += gap + size.x;
        group.content.x = std::max(group.content.x, group.cursor);
        group.content.y = std::max(group.content.y, size.y);

        group.naturalCursor += gap + naturalSize.x;
        group.natural.x = std::max(group.natural.x, group.naturalCursor);
        group.natural.y = std::max(group.natural.y, naturalSize.y);
    }
    else {
        group.cursor += gap + size.y;
        group.content.y = std::max(group.content.y, group.cursor);
        group.content.x = std::max(group.content.x, size.x);

        group.naturalCursor += gap + naturalSize.y;
        group.natural.y = std::max(group.natural.y, group.naturalCursor);
        group.natural.x = std::max(group.natural.x, naturalSize.x);
    }

    group.itemCount++;
}
