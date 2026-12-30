#ifndef DTENGINE_BOXCOLLIDER_H
#define DTENGINE_BOXCOLLIDER_H

#include <DTEngine/Component.hpp>

#include <DTEngine/Utils.hpp>

namespace DTEngine
{

struct Bounds;
class Rigidbody;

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

	// Rigidbody this collider belongs to: the one on its own object or on the
	// nearest ancestor. Colliders sharing it form a compound body: they move
	// with it and don't collide with each other. nullptr = static collider
	Rigidbody* GetAttachedRigidbody() const;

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