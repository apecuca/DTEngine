#ifndef DTENGINE_WORLD_H
#define DTENGINE_WORLD_H

#include <DTEngine/GameObject.hpp>

#include <vector>

namespace DTEngine
{

class World final  : public GameObject
{
friend class WorldSystem;

public:
    ~World();
    World(std::string _name);

    // Instantiated a new object in the world
    EHandle<GameObject> Instantiate(const std::string name);

    // Destroys an object instantiated in the world
    void Destroy(const EHandle<GameObject>& obj);
    void Destroy(GameObject& obj);
    void Destroy(GameObject* obj);

private:
    // Processes the destruction queue
    void ProcessDestroyQueue();

    void WorldAwake();
    void WorldStart();
    void WorldFixedUpdate();
    void WorldUpdate();
    void WorldOnGUI();
    void WorldOnApplicationQuit();

private:
    // References to this world's objects inside the PoolSystem
    std::vector<EntitySlotRef> objectRefs;

    // To be awoken
    std::vector<EntitySlotRef> pendingAwake;
    std::vector<EntitySlotRef> pendingStart;
};

}

#endif