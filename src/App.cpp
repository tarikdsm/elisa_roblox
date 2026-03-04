#include "App.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <windowsx.h>

namespace {
constexpr wchar_t kWindowClassName[] = L"Projeto02GameWindow";
constexpr wchar_t kWindowTitle[] = L"Projeto 02 - Condominio 3D";
}

bool App::Initialize(HINSTANCE instance, int commandShow) {
    instance_ = instance;

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = App::WindowProc;
    windowClass.hInstance = instance_;
    windowClass.hCursor = LoadCursor(nullptr, IDC_ARROW);
    windowClass.lpszClassName = kWindowClassName;

    if (!RegisterClassExW(&windowClass)) {
        return false;
    }

    RECT desiredRect{0, 0, 1280, 720};
    AdjustWindowRect(&desiredRect, WS_OVERLAPPEDWINDOW, FALSE);

    hwnd_ = CreateWindowExW(
        0,
        kWindowClassName,
        kWindowTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        desiredRect.right - desiredRect.left,
        desiredRect.bottom - desiredRect.top,
        nullptr,
        nullptr,
        instance_,
        this);

    if (!hwnd_) {
        return false;
    }

    ShowWindow(hwnd_, commandShow);

    RECT clientRect{};
    GetClientRect(hwnd_, &clientRect);

    if (!renderer_.Initialize(hwnd_, clientRect.right - clientRect.left, clientRect.bottom - clientRect.top)) {
        return false;
    }

    QueryPerformanceFrequency(&clockFrequency_);
    QueryPerformanceCounter(&lastTick_);

    SetMouseLookEnabled(true);
    running_ = true;
    return true;
}

int App::Run() {
    MSG msg{};

    while (running_) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                running_ = false;
                break;
            }

            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        ProcessInput();
        Tick();
        renderer_.Render(scene_);
        DrawDebugHud();
    }

    return static_cast<int>(msg.wParam);
}

void App::ProcessInput() {
    input_.moveForward = ((GetAsyncKeyState('W') & 0x8000) != 0) || ((GetAsyncKeyState(VK_UP) & 0x8000) != 0);
    input_.moveBackward = ((GetAsyncKeyState('S') & 0x8000) != 0) || ((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0);
    input_.moveLeft = ((GetAsyncKeyState('A') & 0x8000) != 0) || ((GetAsyncKeyState(VK_LEFT) & 0x8000) != 0);
    input_.moveRight = ((GetAsyncKeyState('D') & 0x8000) != 0) || ((GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0);
    input_.jumpPressed = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
    input_.sprintHeld = ((GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0);
    input_.lookDeltaX = 0.0f;
    input_.lookDeltaY = 0.0f;

    const bool leftMousePressed = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    if (mouseLookEnabled_) {
        input_.moveForward = input_.moveForward || leftMousePressed;
    }

    if (mouseLookEnabled_ && GetForegroundWindow() == hwnd_) {
        RECT clientRect{};
        GetClientRect(hwnd_, &clientRect);
        const int width = clientRect.right - clientRect.left;
        const int height = clientRect.bottom - clientRect.top;
        if (width > 0 && height > 0) {
            POINT centerPoint{width / 2, height / 2};
            ClientToScreen(hwnd_, &centerPoint);

            POINT cursorPoint{};
            if (GetCursorPos(&cursorPoint)) {
                if (mouseLookInitialized_) {
                    input_.lookDeltaX = static_cast<float>(cursorPoint.x - centerPoint.x);
                    input_.lookDeltaY = static_cast<float>(cursorPoint.y - centerPoint.y);
                }
                SetCursorPos(centerPoint.x, centerPoint.y);
                mouseLookInitialized_ = true;
            }
        }
    } else {
        mouseLookInitialized_ = false;
    }

    if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0) {
        running_ = false;
        PostQuitMessage(0);
    }
}

void App::Tick() {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);

    const double elapsedTicks = static_cast<double>(now.QuadPart - lastTick_.QuadPart);
    deltaSeconds_ = static_cast<float>(elapsedTicks / static_cast<double>(clockFrequency_.QuadPart));
    lastTick_ = now;

    fpsAccumulator_ += deltaSeconds_;
    ++fpsFrameCounter_;
    if (fpsAccumulator_ >= 0.25f) {
        currentFps_ = static_cast<float>(fpsFrameCounter_) / fpsAccumulator_;
        fpsAccumulator_ = 0.0f;
        fpsFrameCounter_ = 0;
    }

    scene_.Update(deltaSeconds_, input_);
}

void App::DrawDebugHud() const {
    if (!hwnd_) {
        return;
    }

    const CharacterState& character = scene_.GetCharacter();

    wchar_t buffer[512]{};
    swprintf_s(
        buffer,
        L"DEBUG HUD\nFPS: %.1f\nPos: X %.2f | Y %.2f | Z %.2f\nYaw: %.2f rad | Pitch: %.2f rad\nGrounded: %s\nMouse Look: %s\nRMB libera mouse | LMB reativa",
        currentFps_,
        character.position.x,
        character.position.y,
        character.position.z,
        character.yawRadians,
        character.pitchRadians,
        character.isGrounded ? L"Yes" : L"No",
        mouseLookEnabled_ ? L"ON" : L"OFF");
    debugText_ = buffer;

    HDC dc = GetDC(hwnd_);
    if (!dc) {
        return;
    }

    RECT rect{12, 12, 520, 170};

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));

    DrawTextW(
        dc,
        debugText_.c_str(),
        -1,
        &rect,
        DT_LEFT | DT_TOP | DT_WORDBREAK);

    ReleaseDC(hwnd_, dc);
}

void App::CenterCursorInClient() const {
    if (!hwnd_) {
        return;
    }

    RECT clientRect{};
    GetClientRect(hwnd_, &clientRect);
    const int width = clientRect.right - clientRect.left;
    const int height = clientRect.bottom - clientRect.top;
    if (width <= 0 || height <= 0) {
        return;
    }

    POINT centerPoint{width / 2, height / 2};
    ClientToScreen(hwnd_, &centerPoint);
    SetCursorPos(centerPoint.x, centerPoint.y);
}

void App::SetMouseLookEnabled(bool enabled) {
    mouseLookEnabled_ = enabled;
    mouseLookInitialized_ = false;

    if (enabled) {
        while (ShowCursor(FALSE) >= 0) {
        }
        CenterCursorInClient();
    } else {
        while (ShowCursor(TRUE) < 0) {
        }
    }
}

LRESULT CALLBACK App::WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    App* app = nullptr;

    if (message == WM_NCCREATE) {
        const CREATESTRUCTW* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        app = reinterpret_cast<App*>(create->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    } else {
        app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    switch (message) {
    case WM_SIZE:
        if (app != nullptr) {
            const int width = LOWORD(lParam);
            const int height = HIWORD(lParam);
            if (width > 0 && height > 0) {
                app->renderer_.Resize(width, height);
            }
        }
        return 0;

    case WM_RBUTTONDOWN:
        if (app != nullptr) {
            app->SetMouseLookEnabled(false);
        }
        return 0;

    case WM_LBUTTONDOWN:
        if (app != nullptr && !app->mouseLookEnabled_) {
            app->SetMouseLookEnabled(true);
        }
        return 0;

    case WM_DESTROY:
        if (app != nullptr) {
            app->SetMouseLookEnabled(false);
        }
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
}
