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

    // Opens a group at the top group's cursor. width/height fix the group's
    // size as seen by its parent (-1 = from its content). Needs a root
    void BeginGroup(bool horizontal, float width, float height, float spacing);

    // Closes the top group (must be Kind::Group) and places it in its parent
    // as one item of its accumulated size
    void EndGroup();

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

        // Height that percentage heights refer to (-1 = none)
        float definedHeight = -1.0f;

        // Size forced by GUILayoutOptions on Begin* (-1 = from the content)
        float fixedWidth = -1.0f;
        float fixedHeight = -1.0f;

        // Distance from origin along the group's axis, after the last item
        float cursor = 0.0f;

        // Size taken by the items so far
        Vector2 content;

        int itemCount = 0;

        // Spacing before this group in its parent, paid when it was opened
        float startGap = 0.0f;
    };

    // Where the next item of group starts, after gap
    static Vector2 NextPosition(const Group& group, float gap);

    // Accounts an item of size placed after gap
    static void Advance(Group& group, float gap, const Vector2& size);

    std::vector<Group> stack;
};

}

#endif
