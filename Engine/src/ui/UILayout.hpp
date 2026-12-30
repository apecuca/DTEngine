#ifndef DTENGINE_UILAYOUT_H
#define DTENGINE_UILAYOUT_H

#include <DTEngine/Utils.hpp>

#include <cstddef>
#include <vector>

namespace DTEngine
{

// Single-pass automatic layout behind GUILayout: a stack of groups, each with
// a cursor that moves down (vertical) or right (horizontal) as items are
// placed. Pure math, owned by the UISystem; rects come out local to the
// coordinate space of the root they were placed in.
// A size of -1 means "automatic" (the item's content size, or the group's
// width for items of a vertical group)
class UILayout
{
public:
    enum class Kind
    {
        ImplicitRoot,   // created by the first layout call outside any area
        Area,           // GUILayout::BeginArea
        Group           // GUILayout::BeginVertical / BeginHorizontal
    };

    void Reset() { stack.clear(); }
    bool IsEmpty() const { return stack.empty(); }
    std::size_t GetSize() const { return stack.size(); }

    // Vertical root over area (local coordinates), whose size is defined
    void PushRoot(Kind kind, const Rect& area);

    // Vertical root of an automatically sized area (Kind::Area) at local
    // (0, 0). Its size is measured, not defined: items of vertical groups
    // stretch to stretchWidth (last frame's natural width; -1 = none, they
    // keep their content width), but percentages see no width or height
    // (they'd be circular). Read the measure with GetTopNaturalSize
    void PushMeasuredRoot(float stretchWidth);

    // Opens a group at the top group's cursor. width/height fix the group's
    // size as seen by its parent (-1 = from its content), padding included:
    // padding insets the group's contents on every side. Needs a root
    void BeginGroup(bool horizontal, float width, float height, float spacing, float padding = 0.0f);

    // Closes the top group (must be Kind::Group) and places it in its parent
    // as one item of its accumulated size (contents plus padding). Returns
    // the group's rect, padding included, in the root's coordinates
    Rect EndGroup();

    // Size the top group's contents would take with every item at its
    // natural size (unstretched): what an automatically sized area measures
    Vector2 GetTopNaturalSize() const { return stack.back().natural; }

    Kind GetTopKind() const { return stack.back().kind; }
    bool IsTopHorizontal() const { return stack.back().horizontal; }

    // Any Kind::Area open
    bool HasArea() const;

    // Pops everything down to the topmost area, the area included. Returns
    // how many groups (Kind::Group) were still open above it. Needs HasArea()
    std::size_t PopArea();

    // Pops entries until size remain. Returns how many of them were groups
    std::size_t PopTo(std::size_t size);

    // Open entries of this kind
    std::size_t CountOpen(Kind kind) const;

    // Width and height of the top group that percentages refer to (-1 = not
    // defined: e.g. the width of a vertical group inside a horizontal one)
    Vector2 GetAvailableSize() const;

    // Rect of the next item in the top group. content is the item's natural
    // size; width/height override it (-1 = automatic). Needs a root
    Rect Next(const Vector2& content, float width, float height, float spacing);

    // Moves the top group's cursor by pixels, without placing an item
    void Space(float pixels);

private:
    struct Group
    {
        Kind kind = Kind::Group;
        bool horizontal = false;

        // Top-left corner of the group
        Vector2 origin;

        // Width that items of a vertical group stretch to (-1 = none: they
        // keep their content width)
        float definedWidth = -1.0f;

        // definedWidth comes from an automatically sized area (last frame's
        // measure): it stretches items, but percentages don't see it
        bool widthIsMeasured = false;

        // Height that percentage heights refer to (-1 = none)
        float definedHeight = -1.0f;

        // Size forced by GUILayoutOptions on Begin* (-1 = from the content)
        float fixedWidth = -1.0f;
        float fixedHeight = -1.0f;

        // Distance from origin along the group's axis, after the last item
        float cursor = 0.0f;

        // Size taken by the items so far
        Vector2 content;

        // Same, with every item at its natural size (never stretched to the
        // group's width), and the cursor along the axis that sums them
        Vector2 natural;
        float naturalCursor = 0.0f;

        int itemCount = 0;

        // Spacing before this group in its parent, paid when it was opened
        float startGap = 0.0f;

        // Inset of the contents on every side (origin is already inset)
        float padding = 0.0f;
    };

    // Where the next item of group starts, after gap
    static Vector2 NextPosition(const Group& group, float gap);

    // Accounts an item of size (as placed) and naturalSize (unstretched)
    // placed after gap
    static void Advance(Group& group, float gap, const Vector2& size, const Vector2& naturalSize);

    std::vector<Group> stack;
};

}

#endif
