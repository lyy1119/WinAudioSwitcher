#include <windows.h>
#include "SoundOutputFormat.h"
#include "TrayManager.h"

int WINAPI WinMain(HINSTANCE instanceHandle, HINSTANCE prevInstance, LPSTR cmdLine, int showCmd) {
    SoundOutputFormat soundManager;
    
    if (!soundManager.init_device()) {
        MessageBox(nullptr, L"初始化音频设备失败。", L"错误", MB_ICONERROR);
        return -1;
    }

    // 将音频管理器的指针注入到托盘管理器中
    TrayManager trayManager(&soundManager);

    if (!trayManager.init_tray(instanceHandle)) {
        MessageBox(nullptr, L"初始化托盘图标失败。", L"错误", MB_ICONERROR);
        return -1;
    }

    MSG msg = {};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}