#pragma once

#include <string>
#include <windows.h>

#include "RendererD3D11.h"

class App {
public:
    bool Initialize(HINSTANCE instance, int commandShow);
    int Run();

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    void ProcessInput();
    void Tick();
    void DrawDebugHud() const;
    void SetMouseLookEnabled(bool enabled);
    void CenterCursorInClient() const;

    HINSTANCE instance_ = nullptr;
    HWND hwnd_ = nullptr;
    bool running_ = false;

    LARGE_INTEGER clockFrequency_{};
    LARGE_INTEGER lastTick_{};
    float deltaSeconds_ = 0.0f;

    mutable std::wstring debugText_{};
    float fpsAccumulator_ = 0.0f;
    int fpsFrameCounter_ = 0;
    float currentFps_ = 0.0f;
    bool mouseLookInitialized_ = false;
    bool mouseLookEnabled_ = true;

    InputState input_{};
    Scene scene_{};
    RendererD3D11 renderer_{};
};
