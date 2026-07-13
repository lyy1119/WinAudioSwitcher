#include "TrayManager.h"
#include <string>

TrayManager::TrayManager(SoundOutputFormat* manager) : hiddenWindow(nullptr), audioManager(manager) {
    ZeroMemory(&trayIconData, sizeof(NOTIFYICONDATA));
}

TrayManager::~TrayManager() {
    remove_tray();
}

LRESULT CALLBACK TrayManager::tray_window_proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    TrayManager* pThis = nullptr;

    if (uMsg == WM_NCCREATE) {
        CREATESTRUCT* pCreate = (CREATESTRUCT*)lParam;
        pThis = (TrayManager*)pCreate->lpCreateParams;
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)pThis);
    } else {
        pThis = (TrayManager*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (pThis) {
        return pThis->handle_message(hwnd, uMsg, wParam, lParam);
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

LRESULT TrayManager::handle_message(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_TRAYICON:
            if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP) {
                POINT cursorPos;
                GetCursorPos(&cursorPos);

                HMENU trayMenu = CreatePopupMenu();

                // 动态获取可用格式并添加菜单项
                if (audioManager) {
                    availableFormats = audioManager->read_available_output_format();
                    if (availableFormats.empty()) {
                        AppendMenu(trayMenu, MF_STRING | MF_GRAYED, 0, L"未找到可用格式");
                    } else {
                        for (size_t i = 0; i < availableFormats.size(); ++i) {
                            std::wstring label = std::to_wstring(availableFormats[i].sampleRate) + L" Hz, " + 
                                                 std::to_wstring(availableFormats[i].bitDepth) + L" Bit";
                            AppendMenu(trayMenu, MF_STRING, ID_FORMAT_BASE + i, label.c_str());
                        }
                    }
                }

                AppendMenu(trayMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenu(trayMenu, MF_STRING, ID_TRAY_EXIT, L"退出 (Exit)");

                SetForegroundWindow(hwnd);
                TrackPopupMenu(trayMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, cursorPos.x, cursorPos.y, 0, hwnd, nullptr);
                DestroyMenu(trayMenu);
            }
            break;

        case WM_COMMAND:
            if (LOWORD(wParam) == ID_TRAY_EXIT) {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            } 
            else if (LOWORD(wParam) >= ID_FORMAT_BASE && LOWORD(wParam) < ID_FORMAT_BASE + availableFormats.size()) {
                // 处理格式修改事件
                size_t index = LOWORD(wParam) - ID_FORMAT_BASE;
                if (audioManager) {
                    bool success = audioManager->set_output_format(availableFormats[index]);
                    if (!success) {
                        MessageBox(hwnd, L"修改失败，这通常是因为需要管理员权限。", L"权限不足", MB_ICONWARNING | MB_SYSTEMMODAL);
                    }
                }
            }
            break;

        case WM_CLOSE:
            DestroyWindow(hwnd);
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

bool TrayManager::create_hidden_window(HINSTANCE instanceHandle) {
    const wchar_t className[] = L"AudioTrayHiddenWindow";
    
    WNDCLASS windowClass = {};
    windowClass.lpfnWndProc = tray_window_proc;
    windowClass.hInstance = instanceHandle;
    windowClass.lpszClassName = className;

    RegisterClass(&windowClass); // 忽略重复注册的错误

    // 将 this 指针作为 lpParam 传递给窗口
    hiddenWindow = CreateWindow(className, L"Tray Window", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, instanceHandle, this);
    return hiddenWindow != nullptr;
}

bool TrayManager::init_tray(HINSTANCE instanceHandle) {
    if (!create_hidden_window(instanceHandle)) return false;

    trayIconData.cbSize = sizeof(NOTIFYICONDATA);
    trayIconData.hWnd = hiddenWindow;
    trayIconData.uID = 1;
    trayIconData.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    trayIconData.uCallbackMessage = WM_TRAYICON;
    trayIconData.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    lstrcpy(trayIconData.szTip, L"Sound Format Manager");

    return Shell_NotifyIcon(NIM_ADD, &trayIconData) == TRUE;
}

void TrayManager::remove_tray() {
    if (trayIconData.hWnd) {
        Shell_NotifyIcon(NIM_DELETE, &trayIconData);
        trayIconData.hWnd = nullptr;
    }
    if (hiddenWindow) {
        DestroyWindow(hiddenWindow);
        hiddenWindow = nullptr;
    }
}