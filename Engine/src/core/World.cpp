#include <World.hpp>

#include <DTEngine/GameObject.hpp>
#include "system/SystemRegistry.hpp"
#include "system/PoolSystem.hpp"

#include <algorithm>
#include <cstddef>

using namespace DTEngine;

namespace
{

// Calls fn(object) for each live, active object among the first 'count'
// refs. Indexed instead of range-for: a callback may Instantiate, which grows
// (and may reallocate) refs mid-loop. Objects created during a pass are past
// 'count' and wait for the next frame, after their Awake/Start
template <typename Fn>
void ForEachActiveObject(const std::vector<EntitySlotRef>& refs, std::size_t count, Fn&& fn)
{
    for (std::size_t i = 0; i < count && i < refs.size(); i++) {
        // By value: refs may reallocate while fn runs
        EntitySlotRef ref = refs[i];
        if (!ref.IsLive()) continue;

        GameObject* obj = static_cast<GameObject*>(ref.ptr);
        if (obj->active)
            fn(obj);
    }
}

}

World::~World()
{
    // Objects live in the global pool; release them with their world
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();
    if (pool == nullptr)
        return;

    // Indexed with a live size: Release runs destructors, which call OnDestroy
    for (std::size_t i = 0; i < objectRefs.size(); i++) {
        EntitySlotRef ref = objectRefs[i];
        if (ref.IsAlive())
            pool->Release(ref.ptr);
    }
}

World::World(std::string _name) :
    GameObject(_name)
{
    //
}

EntityHandle<GameObject> World::Instantiate(const std::string name)
{
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();

    EntitySlotRef ref = pool->Acquire(std::make_unique<GameObject>(name));
    objectRefs.emplace_back(ref);
    pendingAwake.emplace_back(ref);
    pendingStart.emplace_back(ref);

    return EntityHandle<GameObject>(ref);
}

void World::Destroy(const EntityHandle<GameObject>& obj)
{
    Destroy(obj.Get());
}

void World::Destroy(GameObject& obj)
{
    Destroy(&obj);
}

void World::Destroy(GameObject* obj)
{
    if (obj == nullptr)
        return;

    // Indexed: MarkForDestruction fires OnMarkedForDestruction, which may
    // Instantiate and reallocate objectRefs. An object is listed only once
    for (std::size_t i = 0; i < objectRefs.size(); i++) {
        EntitySlotRef ref = objectRefs[i];
        if (!ref.IsAlive() || ref.ptr != obj) continue;

        static_cast<GameObject*>(ref.ptr)->MarkForDestruction();
        break;
    }
}

void World::ProcessDestroyQueue()
{
    PoolSystem* pool = SystemRegistry::GetSystem<PoolSystem>();
    if (pool == nullptr)
        return;

    // Both loops are indexed with a live size: OnDestroy (and the destructors
    // run by Release) may Instantiate, reallocating objectRefs mid-loop.
    // Objects created here are alive and survive the erase below

    // Release marked components before their owners so the component
    // slots are returned to the pool as well
    for (std::size_t i = 0; i < objectRefs.size(); i++) {
        EntitySlotRef ref = objectRefs[i];
        if (ref.IsAlive())
            static_cast<GameObject*>(ref.ptr)->ProcessComponentDestructionQueue();
    }

    for (std::size_t i = 0; i < objectRefs.size(); i++) {
        EntitySlotRef ref = objectRefs[i];
        if (!ref.IsAlive()) continue;

        GameObject* gameObject = static_cast<GameObject*>(ref.ptr);
        if (gameObject->markedForDestruction)
            pool->Release(gameObject);
    }

    std::erase_if(objectRefs, [](const EntitySlotRef& ref) { return !ref.IsAlive(); });
}

void World::WorldAwake()
{
    if (pendingAwake.empty())
        return;

    // Copy to avoid changes mid passing
    std::vector<EntitySlotRef> vCopy = pendingAwake;
    pendingAwake.clear();

    for (auto& ref : vCopy)
        if (ref.IsLive())
            static_cast<GameObject*>(ref.ptr)->InternalAwake();

}

void World::WorldStart()
{
    if (pendingStart.empty())
        return;

    // Copy to avoid changes mid passing
    std::vector<EntitySlotRef> vCopy = pendingStart;
    pendingStart.clear();

    for (auto& ref : vCopy)
        if (ref.IsLive())
            static_cast<GameObject*>(ref.ptr)->InternalStart();
}

void World::WorldFixedUpdate()
{
    ForEachActiveObject(objectRefs, objectRefs.size(),
        [](GameObject* obj) { obj->InternalFixedUpdate(); });
}

void World::WorldUpdate()
{
    // Call start/awake on unstarted/awaken objects
    WorldAwake();
    WorldStart();

    // One count for both passes: an object instantiated during Update
    // skips this frame's LateUpdate as well, not just the rest of Update.
    // IsLive skips objects destroyed earlier in the current frame
    const std::size_t count = objectRefs.size();

    ForEachActiveObject(objectRefs, count,
        [](GameObject* obj) { obj->InternalUpdate(); });

    ForEachActiveObject(objectRefs, count,
        [](GameObject* obj) { obj->InternalLateUpdate(); });
}

void World::WorldOnGUI()
{
    ForEachActiveObject(objectRefs, objectRefs.size(),
        [](GameObject* obj) { obj->InternalOnGUI(); });
}

void World::WorldOnApplicationQuit()
{
    // Not ForEachActiveObject: inactive objects get it too, so they can
    // save their state. Objects that never had their Awake (instantiated
    // after this frame's WorldAwake) are skipped. Indexed over the initial
    // count: a callback may Instantiate, which grows objectRefs
    const std::size_t count = objectRefs.size();
    for (std::size_t i = 0; i < count; i++) {
        EntitySlotRef ref = objectRefs[i];
        if (!ref.IsLive()) continue;

        bool awoken = std::none_of(pendingAwake.begin(), pendingAwake.end(),
            [&ref](const EntitySlotRef& pending) { return pending.ptr == ref.ptr; });

        if (awoken)
            static_cast<GameObject*>(ref.ptr)->InternalOnApplicationQuit();
    }
}
