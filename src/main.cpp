#include "App.h"
#include <windows.h>

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int commandShow) {
    App app;
    if (!app.Initialize(instance, commandShow)) {
        MessageBoxW(
            nullptr,
            L"Falha ao inicializar o jogo. Verifique os drivers de video e os componentes do DirectX.",
            L"Projeto 02 - Erro de Inicializacao",
            MB_OK | MB_ICONERROR);
        return -1;
    }

    return app.Run();
}
