#pragma once
#include "Math.h"
#include "Window.h"

class Camera
{
public:

    Vec3 position;
    Vec3 target;

    Vec3 forward;
    Vec3 right;
    Vec3 up = Vec3(0, 1, 0);

    float yaw = 180.0f;

    float distance = 6.0f;
    float height = 4.0f;
    float targetHeight = 1.0f;

    float mouseSensitivity = 0.05f;

    bool isRotating = false;
    POINT savedMousePos = {};

    //update pos
    void update(const Vec3& playerPosition)
    {
        float yawRad = yaw * 3.1415926f / 180.0f;

        forward = Vec3(cosf(yawRad), 0.0f, sinf(yawRad));

        right = Vec3(sinf(yawRad), 0.0f, -cosf(yawRad));

        target = playerPosition + Vec3(0, targetHeight, 0);

        position = target - forward * distance + Vec3(0, height, 0);

    }

    Matrix getView()
    {
        return Matrix::LookAt(position, target, up);
    }

    void updateInput(Window& win)
    {
        bool leftMouseDown = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;

        bool windowFocused = GetForegroundWindow() == win.hwnd;

        bool shouldRotate = leftMouseDown && windowFocused;

        POINT clientCenter;

        clientCenter.x = win.width / 2;
        clientCenter.y = win.height / 2;

        ClientToScreen(win.hwnd, &clientCenter);

        if (shouldRotate && !isRotating)
        {
            GetCursorPos(&savedMousePos);

            isRotating = true;

            ShowCursor(FALSE);

            SetCursorPos(clientCenter.x, clientCenter.y);


        }

        else if (!shouldRotate && isRotating)
        {
            stopRotation();

        }

        else if (isRotating)
        {
            POINT mousePos;

            GetCursorPos(&mousePos);

            float mouseX = float(mousePos.x - clientCenter.x);

            yaw += mouseX * mouseSensitivity;

            SetCursorPos(clientCenter.x, clientCenter.y);
        }
    }

    void stopRotation()
    {
        if (isRotating)
        {
            isRotating = false;

            SetCursorPos(savedMousePos.x, savedMousePos.y);

            ShowCursor(TRUE);
        }
    }
};