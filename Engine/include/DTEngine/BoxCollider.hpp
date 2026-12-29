#ifndef DTENGINE_BOXCOLLIDER_H
#define DTENGINE_BOXCOLLIDER_H

#include <DTEngine/Component.hpp>

#include <DTEngine/Utils.hpp>

namespace DTEngine
{

struct Bounds;

// How two colliders' values are combined on contact.
// Order = priority when two colliders disagree (higher wins)
enum class CombineMode { Average, Minimum, Maximum };

class BoxCollider : public Component
{
public:
	~BoxCollider();
	BoxCollider(GameObject& _gameObject);

public:
	Bounds GetBounds() const;

public:
	Vector2 size;
	Vector2 offset;
	bool sensor;
	float   bounciness;
	CombineMode bounceCombine;
	float   friction;
};

//
// Bounds
//

struct Bounds
{
public:
	Vector2 min;
	Vector2 max;
};

//
// Collision
//

enum CollisionType { ENTER, STAY, EXIT };

struct Collision
{
public:
	Collision(CollisionType _type, BoxCollider& _a, BoxCollider& _b) :
		type(_type), a(_a), b(_b) 
		{ }

	const CollisionType type;
	BoxCollider& a;
	BoxCollider& b;
};

}

#endif