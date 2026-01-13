#include "app.h"

// Инициализация иконки в трее
void tray_init(HWND hwnd) {
    wprintf(L"Инициализация иконки в трее для окна: %p\n", hwnd);
    
    // Проверка окна
    if (!IsWindow(hwnd)) {
        wprintf(L"ОШИБКА: Неверный handle окна!\n");
        return;
    }
    
    ZeroMemory(&app.nid, sizeof(app.nid));
    app.nid.cbSize = sizeof(NOTIFYICONDATA);
    app.nid.hWnd = hwnd;
    app.nid.uID = 100;
    app.nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    app.nid.uCallbackMessage = WM_TRAYICON;
    
    // Временная иконка для теста
    app.nid.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    
    wcscpy(app.nid.szTip, L"CopyRunner - Отслеживание активно");
    
    if (!Shell_NotifyIcon(NIM_ADD, &app.nid)) {
        DWORD error = GetLastError();
        wprintf(L"ОШИБКА Shell_NotifyIcon: %lu\n", error);
        return;
    }
    
    // Обновляем на нормальную иконку
    tray_update_icon();
    
    wprintf(L"Иконка успешно добавлена в трей\n");
}

// Функция для смены иконки в трее
void tray_update_icon(void) {
    if (app.nid.cbSize == 0) return;
    
    // Выбираем иконку в зависимости от состояния
    HICON new_icon;
    if (app.is_running) {
        new_icon = app.hIconRun ? app.hIconRun : LoadIcon(NULL, IDI_APPLICATION);
    } else {
        new_icon = app.hIconNormal ? app.hIconNormal : LoadIcon(NULL, IDI_APPLICATION);
    }
    
    // Меняем иконку
    app.nid.hIcon = new_icon;
    app.nid.uFlags = NIF_ICON;
    
    if (!Shell_NotifyIcon(NIM_MODIFY, &app.nid)) {
        wprintf(L"ОШИБКА: Не удалось обновить иконку\n");
    } else {
        wprintf(L"Иконка обновлена: %s\n", app.is_running ? "run.ico" : "normal.ico");
    }
}

// Создание выпадающего меню команд
HMENU create_commands_menu(void) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return NULL;
    
    if (app.commands && app.command_count > 0) {
        for (int i = 0; i < app.command_count; i++) {
            wchar_t menuItem[256];
            
            if (i == app.current_command) {
                swprintf(menuItem, 256, L"%ls ✓", app.commands[i].name);
            } else {
                swprintf(menuItem, 256, L"%ls", app.commands[i].name);
            }
            
            AppendMenu(hMenu, MF_STRING, ID_MENU_COMMAND_BASE + i, menuItem);
        }
    } else {
        // Если нет команд, показываем заглушку
        AppendMenu(hMenu, MF_STRING | MF_GRAYED, ID_MENU_COMMAND_BASE, L"Нет команд");
    }
    
    return hMenu;
}

// Создание выпадающего меню режимов
HMENU create_modes_menu(void) {
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return NULL;
    
    // Проверяем, что текущая команда существует
    if (app.current_command < app.command_count && 
        app.commands && 
        app.commands[app.current_command].modes) {
        
        Command* cmd = &app.commands[app.current_command];
        
        for (int i = 0; i < cmd->mode_count; i++) {
            wchar_t menuItem[256];
            
            if (i == app.current_mode) {
                swprintf(menuItem, 256, L"%ls ✓", cmd->modes[i]);
            } else {
                swprintf(menuItem, 256, L"%ls", cmd->modes[i]);
            }
            
            AppendMenu(hMenu, MF_STRING, ID_MENU_MODE_BASE + i, menuItem);
        }
    } else {
        // Если нет режимов, показываем заглушку
        AppendMenu(hMenu, MF_STRING | MF_GRAYED, ID_MENU_MODE_BASE, L"Нет режимов");
    }
    
    return hMenu;
}

// Показать контекстное меню
void tray_show_menu(void) {
    // Уничтожаем старое меню, если оно существует
    if (app.hMainMenu) {
        DestroyMenu(app.hMainMenu);
        app.hMainMenu = NULL;
    }
    
    // Создаем главное меню
    app.hMainMenu = CreatePopupMenu();
    if (!app.hMainMenu) {
        MessageBox(app.hwnd, L"Не удалось создать главное меню", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    
    // Пересоздаем выпадающие меню с актуальными данными
    if (app.hCommandsMenu) {
        DestroyMenu(app.hCommandsMenu);
    }
    app.hCommandsMenu = create_commands_menu();
    
    if (app.hModesMenu) {
        DestroyMenu(app.hModesMenu);
    }
    app.hModesMenu = create_modes_menu();
    
    if (!app.hCommandsMenu || !app.hModesMenu) {
        MessageBox(app.hwnd, L"Не удалось создать подменю", L"Ошибка", MB_OK | MB_ICONERROR);
        return;
    }
    
    // 1. Пункт "Остановить/Продолжить отслеживание"
    const wchar_t* toggleText;
    if (app.is_running) {
        toggleText = L"Остановить (alt + c)";
    } else {
        toggleText = L"Продолжить (alt + c)";
    }
    
    AppendMenu(app.hMainMenu, MF_STRING, ID_MENU_TOGGLE, toggleText);
    AppendMenu(app.hMainMenu, MF_SEPARATOR, 0, NULL);
    
    // 2. Выпадающее меню "Команда"
    if (app.commands && app.current_command < app.command_count) {
        AppendMenu(app.hMainMenu, MF_POPUP, (UINT_PTR)app.hCommandsMenu, 
                   app.commands[app.current_command].name);
    } else {
        AppendMenu(app.hMainMenu, MF_STRING | MF_GRAYED, 0, L"Команда");
    }
    
    // 3. Выпадающее меню "Режим"
    if (app.commands && 
        app.current_command < app.command_count &&
        app.commands[app.current_command].modes &&
        app.current_mode < app.commands[app.current_command].mode_count) {
        
        AppendMenu(app.hMainMenu, MF_POPUP, (UINT_PTR)app.hModesMenu,
                   app.commands[app.current_command].modes[app.current_mode]);
    } else {
        AppendMenu(app.hMainMenu, MF_STRING | MF_GRAYED, 0, L"Режим");
    }
    
    AppendMenu(app.hMainMenu, MF_SEPARATOR, 0, NULL);
    
    // 4. Пункт "Выход"
    AppendMenu(app.hMainMenu, MF_STRING, ID_MENU_EXIT, L"Выход");
    
    // Получаем позицию курсора
    POINT cursorPos;
    GetCursorPos(&cursorPos);
    
    // Устанавливаем активное окно для корректной работы меню
    SetForegroundWindow(app.hwnd);
    
    // Отображаем меню
    TrackPopupMenu(
        app.hMainMenu,
        TPM_RIGHTBUTTON | TPM_RIGHTALIGN | TPM_BOTTOMALIGN,
        cursorPos.x,
        cursorPos.y,
        0,
        app.hwnd,
        NULL
    );
    
    // Сигнализируем системе о завершении работы с меню
    PostMessage(app.hwnd, WM_NULL, 0, 0);
}

// Обновление состояния меню после выбора
void tray_update_menu_state(void) {
    if (app.hCommandsMenu) {
        DestroyMenu(app.hCommandsMenu);
        app.hCommandsMenu = NULL;
    }
    
    if (app.hModesMenu) {
        DestroyMenu(app.hModesMenu);
        app.hModesMenu = NULL;
    }
}

// Функция для обновления иконки и подсказки
void tray_update_state(void) {
    tray_update_icon();
    tray_update_tip();
}

// Обновление подсказки иконки
void tray_update_tip(void) {
    if (app.nid.cbSize == 0) return;
    
    wcscpy(app.nid.szTip, app.is_running ? 
           L"CopyRunner - Отслеживание активно" : 
           L"CopyRunner - Отслеживание остановлено");
    
    app.nid.uFlags = NIF_TIP;
    Shell_NotifyIcon(NIM_MODIFY, &app.nid);
}

// Удаление иконки из трея
void tray_cleanup(void) {
    if (app.hMainMenu) {
        DestroyMenu(app.hMainMenu);
        app.hMainMenu = NULL;
    }
    
    if (app.hCommandsMenu) {
        DestroyMenu(app.hCommandsMenu);
        app.hCommandsMenu = NULL;
    }
    
    if (app.hModesMenu) {
        DestroyMenu(app.hModesMenu);
        app.hModesMenu = NULL;
    }
    
    if (app.nid.cbSize > 0) {
        Shell_NotifyIcon(NIM_DELETE, &app.nid);
    }
    
    ZeroMemory(&app.nid, sizeof(app.nid));
}