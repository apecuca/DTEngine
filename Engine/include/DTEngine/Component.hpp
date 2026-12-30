#ifndef DTENGINE_COMPONENT_H
#define DTENGINE_COMPONENT_H

#include <DTEngine/Entity.hpp>

namespace DTEngine
{

class GameObject;
struct Collision;

class Component : public Entity 
{
friend class GameObject;

public:
    virtual ~Component();
    Component(GameObject& _gameObject);

private:
    // Called before Start
    virtual void Awake() {}

    // Called before the first frame is rendered
    virtual void Start() {}

    // Called before every physics update, runs on a fixed timer
    virtual void FixedUpdate() {}

    // Main loop, called every frame
    virtual void Update() {}

    // Called every frame after Update
    virtual void LateUpdate() {}

    // Called once per frame after LateUpdate, the only place where
    // GUI/GUILayout calls are valid. Immediate mode: describe the UI
    // again every frame, nothing persists
    virtual void OnGUI() {}

    // Called the instant the component is marked for destruction (on RemoveComponent(c))
    virtual void OnMarkedForDestruction() {}

    // Called right before the component is destroyed
    virtual void OnDestroy() {}

    // Called once before the application quits (ApplicationManager::Quit()
    // or the window being closed), before OnDestroy. Reaches every component
    // of the active world, even disabled ones or on inactive objects, so it's
    // the place to save state. Quit() and LoadWorld() do nothing here
    virtual void OnApplicationQuit() {}

    virtual void OnCollisionEnter(Collision& collision) {};
    virtual void OnCollisionStay(Collision& collision) {};
    virtual void OnCollisionExit(Collision& collision) {};

    virtual void OnSensorEnter(Collision& collision) {};
    virtual void OnSensorStay(Collision& collision) {};
    virtual void OnSensorExit(Collision& collision) {};

public:
    GameObject& gameObject;
    bool enabled = true;
};

}

#endif