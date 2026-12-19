#ifndef DTENGINE_SCREENMANAGER_H
#define DTENGINE_SCREENMANAGER_H

//
// This class serves as a communication interface
// with the main window (screen)
//

namespace DTEngine
{

struct Vector2;

class ScreenManager final
{

public:
    // Size of the window in pixels. Follows resizes; {0, 0} before the
    // window exists. Inside OnGUI prefer GUI::GetScreenSize(), which stays
    // fixed for the whole GUI frame
    static Vector2 GetScreenSize();
    static float GetScreenWidth();
    static float GetScreenHeight();

private:
    ~ScreenManager() = default;
    ScreenManager() = default;

};

}

#endif
