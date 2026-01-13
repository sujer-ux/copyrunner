#include "app.h"
#include "clipboard.h"
#include "hotkey.h"  // Добавляем

AppState app;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

int main() {
    HINSTANCE hInstance = GetModuleHandle(NULL);
    
    WNDCLASSEX wc = {0};
    const wchar_t* className = L"CopyRunnerWindowClass";

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    
    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, L"Не удалось зарегистрировать класс окна", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }

    app.hwnd = CreateWindowEx(
        0,
        className,
        L"CopyRunner",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        100, 100,
        NULL, NULL, hInstance, NULL
    );

    if (!app.hwnd) {
        MessageBox(NULL, L"Не удалось создать окно", L"Ошибка", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(app.hwnd, SW_HIDE);
    UpdateWindow(app.hwnd);

    app_init(hInstance);
    
    // Инициализируем перехватчик буфера обмена
    clipboard_init(app.hwnd);
    
    // Инициализируем горячие клавиши
    hotkey_init(app.hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    app_cleanup();
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            // Задержка для полной инициализации окна
            SetTimer(hwnd, 1, 100, NULL); // Таймер на 100ms
            return 0;
        }

        case WM_TIMER: {
            if (wParam == 1) {
                KillTimer(hwnd, 1);
                tray_init(hwnd);
            }
            return 0;
        }

        case WM_TRAYICON: {
            if (lParam == WM_RBUTTONUP) {
                tray_show_menu();
            }
            return 0;
        }
        
        case WM_HOTKEY: {
            // Обработка горячих клавиш
            handle_hotkey(wParam);
            return 0;
        }
        
        case WM_CLIPBOARDUPDATE: {
            wprintf(L"Получено сообщение WM_CLIPBOARDUPDATE\n");
            process_clipboard_update();
            return 0;
        }
        
        case WM_DRAWCLIPBOARD: {
            wprintf(L"Получено сообщение WM_DRAWCLIPBOARD\n");
            process_clipboard_update();
            return 0;
        }

        case WM_COMMAND: {
            WORD menuId = LOWORD(wParam);
            
            switch (menuId) {
                case ID_MENU_EXIT:
                    DestroyWindow(hwnd);
                    break;
                    
                case ID_MENU_TOGGLE:
                    app.is_running = !app.is_running;
                    tray_update_state();
                    wprintf(L"Отслеживание %ls\n", app.is_running ? L"запущено" : L"остановлено");
                    break;
                    
                default:
                    if (menuId >= ID_MENU_COMMAND_BASE && menuId < ID_MENU_COMMAND_BASE + 100) {
                        int commandIndex = menuId - ID_MENU_COMMAND_BASE;
                        
                        if (commandIndex < app.command_count) {
                            app.current_command = commandIndex;
                            app.current_mode = 0;
                            tray_update_menu_state();
                            wprintf(L"Выбрана команда: %ls\n", app.commands[commandIndex].name);
                        }
                    }
                    else if (menuId >= ID_MENU_MODE_BASE && menuId < ID_MENU_MODE_BASE + 100) {
                        int modeIndex = menuId - ID_MENU_MODE_BASE;
                        
                        if (app.commands && 
                            app.current_command < app.command_count &&
                            modeIndex < app.commands[app.current_command].mode_count) {
                            
                            app.current_mode = modeIndex;
                            tray_update_menu_state();
                            wprintf(L"Выбран режим: %ls\n", 
                                   app.commands[app.current_command].modes[modeIndex]);
                        }
                    }
                    break;
            }
            return 0;
        }

        case WM_DESTROY: {
            hotkey_cleanup();
            clipboard_cleanup();
            tray_cleanup();
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}