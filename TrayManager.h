#pragma once
#include <windows.h>
#include <shellapi.h>
#include <vector>
#include "SoundOutputFormat.h"

#define WM_TRAYICON (WM_USER + 1)
#define ID_TRAY_EXIT 1001
#define ID_FORMAT_BASE 2000 // 用于动态生成格式菜单项的基准 ID

class TrayManager {
public:
    TrayManager(SoundOutputFormat* manager);
    ~TrayManager();

    bool init_tray(HINSTANCE instanceHandle);
    void remove_tray();

private:
    NOTIFYICONDATA trayIconData;
    HWND hiddenWindow;
    SoundOutputFormat* audioManager;
    std::vector<AudioFormat> availableFormats;

    static LRESULT CALLBACK tray_window_proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    LRESULT handle_message(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    bool create_hidden_window(HINSTANCE instanceHandle);
};