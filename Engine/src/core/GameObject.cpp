#include <GameObject.hpp>

#include <DTEngine/World.hpp>
#include <DTEngine/Component.hpp>
#include <DTEngine/BoxCollider.hpp>
#include "system/SystemRegistry.hpp"
#include "system/PhysicsSystem.hpp"
#include "system/PoolSystem.hpp"
#include "system/UISystem.hpp"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>

using namespace DTEngine;

namespace
{

// Calls fn(component) for each live, enabled component. Indexed over the
// count taken at the start: a callback may AddComponent, which grows (and
// may reallocate) refs mid-loop. Components added during a pass wait for the next one
template <typename Fn>
void ForEachEnabledComponent(const std::vector<EntitySlotRef>& refs, Fn&& fn)
{
    const std::size_t count = refs.size();
    for (std::size_t i = 0; i < count; i++) {
        // By value: refs may reallocate while fn runs
        EntitySlotRef ref = refs[i];
        if (!ref.IsLive()) continue;

        Component* c = static_cast<Component*>(ref.ptr);
        if (c->enabled)
            fn(c);
    }
}

}

GameObject::~GameObject()
{
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();
    if (pool != nullptr) {
        // Destroyed whatever wasn't marked before. Safety net.
        // Indexed with a live size: OnDestroy may AddComponent, and whatever
        // it adds must be released here too instead of leaking in the pool
        for (std::size_t i = 0; i < componentRefs.size(); i++) {
            EntitySlotRef ref = componentRefs[i];
            if (!ref.IsAlive()) continue;

            static_cast<Component*>(ref.ptr)->OnDestroy();
            pool->Release(ref.ptr);
        }

        pool->DeleteEntity(transform);
    }
}

GameObject::GameObject(std::string _name) :
    Entity(),
    clickable(true),
    name(_name)
{
    SetLayer("Default");

    // The transform lives outside the component list: it doesn't take part
    // in GetComponent/lifecycle calls and is released with the object itself
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();
    transform = pool->PoolEntity<Transform>(*this);
}

void GameObject::MarkForDestruction()
{
    if (markedForDestruction)
        return;

    markedForDestruction = true;

    // Destruction cascades down the hierarchy. This must happen before the
    // transform is marked: marking it invalidates the transform handle
    Transform* ownTransform = transform.Get();
    if (ownTransform != nullptr) {
        // Copy: marking a child invalidates its handle inside the original vector
        auto childrenCopy = ownTransform->children;
        for (auto& child : childrenCopy) {
            Transform* childTransform = child.Get();
            if (childTransform != nullptr)
                childTransform->gameObject.MarkForDestruction();
        }

        // Marked so handles to the transform invalidate along with the object
        ownTransform->markedForDestruction = true;
    }

    for (auto& ref : componentRefs) {
        if (!ref.IsAlive()) continue;
        static_cast<Component*>(ref.ptr)->markedForDestruction = true;
    }

    // Notified only once everything above is marked, so a handler 
    // observes a consistently dead object.
    // The transform is not notified, it stays outside the component lifecycle
    std::vector<EntitySlotRef> notifyRefs = componentRefs;

    for (auto& ref : notifyRefs) {
        if (!ref.IsAlive()) continue;
        static_cast<Component*>(ref.ptr)->OnMarkedForDestruction();
    }
}

void GameObject::ProcessComponentDestructionQueue()
{
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();
    if (pool == nullptr)
        return;

    // Indexed with a live size: OnDestroy may AddComponent, growing (and
    // reallocating) componentRefs mid-loop
    for (std::size_t i = 0; i < componentRefs.size(); i++) {
        EntitySlotRef ref = componentRefs[i];
        if (!ref.IsAlive()) continue;

        Component* component = static_cast<Component*>(ref.ptr);
        if (component->markedForDestruction) {
            // Last call while the component is still constructed. Release runs
            // its destructor, and a destructor can't dispatch to the override
            component->OnDestroy();
            pool->Release(ref.ptr);
        }
    }

    std::erase_if(componentRefs, [](const EntitySlotRef& ref) { return !ref.IsAlive(); });
}

EntitySlotRef GameObject::AddComponentImpl(std::unique_ptr<Component> component)
{
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();

    EntitySlotRef ref = pool->Acquire(std::move(component));
    componentRefs.emplace_back(ref);

    return ref;
}

EntitySlotRef GameObject::FindComponentImpl(const std::type_info& type) const
{
    EntitySlotRef found;

    for (const auto& ref : componentRefs) {
        if (!ref.IsAlive()) continue;

        if (typeid(*ref.ptr) == type)
            found = ref;
    }

    return found;
}

EntityHandle<GameObject> GameObject::GetHandle() const
{
    return EntityHandle<GameObject>(selfRef);
}

void GameObject::SetLayer(const std::string& layerName)
{
    // PhysicsSystem may not exist yet during engine bootstrap; skip validation then
    PhysicsSystem* physics = SystemRegistry::GetSystem<PhysicsSystem>();
    if (physics != nullptr && !physics->HasLayer(layerName)) {
        std::cerr << "[GameObject] SetLayer: layer '" << layerName << "' does not exist\n";
        return;
    }

    layer = layerName;
}

std::string GameObject::GetLayer() const
{
    return layer;
}

void GameObject::SetTag(const std::string& newTag)
{
    tag = newTag;
}

std::string GameObject::GetTag() const
{
    return tag;
}

bool GameObject::CompareTag(const std::string& otherTag) const
{
    return tag == otherTag;
}

// The lifecycle passes skip components destroyed mid-frame (IsLive) and
// disabled ones; see ForEachEnabledComponent

void GameObject::InternalAwake()
{
    ForEachEnabledComponent(componentRefs, [](Component* c) { c->Awake(); });
}

void GameObject::InternalStart()
{
    ForEachEnabledComponent(componentRefs, [](Component* c) { c->Start(); });
}

void GameObject::InternalFixedUpdate()
{
    ForEachEnabledComponent(componentRefs, [](Component* c) { c->FixedUpdate(); });
}

void GameObject::InternalUpdate()
{
    ForEachEnabledComponent(componentRefs, [](Component* c) { c->Update(); });
}

void GameObject::InternalLateUpdate()
{
    ForEachEnabledComponent(componentRefs, [](Component* c) { c->LateUpdate(); });
}

void GameObject::InternalOnGUI()
{
    UISystem* ui = SystemRegistry::GetSystem<UISystem>();
    if (ui == nullptr)
        return;

    ForEachEnabledComponent(componentRefs, [ui](Component* c) {
        ui->BeginComponentScope(*c);
        c->OnGUI();
        ui->EndComponentScope();
    });
}

void GameObject::InternalOnApplicationQuit()
{
    // Not ForEachEnabledComponent: disabled components get it too, so they
    // can save their state. Same indexed loop over the initial count, since
    // a callback may AddComponent
    const std::size_t count = componentRefs.size();
    for (std::size_t i = 0; i < count; i++) {
        EntitySlotRef ref = componentRefs[i];
        if (ref.IsLive())
            static_cast<Component*>(ref.ptr)->OnApplicationQuit();
    }
}

void GameObject::ReceiveCollisionMessage(Collision& collision)
{
    // A callback may destroy this object: that marks every component, so
    // the ones after it fail IsLive and are not notified any more.
    // A disabled component only skips itself
    ForEachEnabledComponent(componentRefs, [&collision](Component* c) {
        switch (collision.type) {
            case CollisionType::ENTER:
                c->OnCollisionEnter(collision);
                break;

            case CollisionType::STAY:
                c->OnCollisionStay(collision);
                break;

            case CollisionType::EXIT:
                c->OnCollisionExit(collision);
                break;
        }
    });
}

void GameObject::ReceiveSensorMessage(Collision& collision)
{
    // Same rules as ReceiveCollisionMessage
    ForEachEnabledComponent(componentRefs, [&collision](Component* c) {
        switch (collision.type) {
            case CollisionType::ENTER:
                c->OnSensorEnter(collision);
                break;

            case CollisionType::STAY:
                c->OnSensorStay(collision);
                break;

            case CollisionType::EXIT:
                c->OnSensorExit(collision);
                break;
        }
    });
}