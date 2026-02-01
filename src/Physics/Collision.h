#pragma once
#include "../World/GameObject.h" // Need the GameObject definition

class Collision {
public:
    // Checks if two Axis-Aligned Bounding Boxes (A and B) overlap
    static bool CheckAABB(const GameObject& a, const GameObject& b) {
        // Collision on X-axis: A's right edge is past B's left AND A's left edge is before B's right.
        bool collisionX = a.Right() >= b.Left() &&
                          b.Right() >= a.Left();

        // Collision on Y-axis: A's top edge is past B's bottom AND A's bottom edge is before B's top.
        bool collisionY = a.Top() >= b.Bottom() &&
                          b.Top() >= a.Bottom();

        // Collision only occurs if both axes overlap
        return collisionX && collisionY;
    }
};