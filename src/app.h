#ifndef APP_H
#define APP_H

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tchar.h>
#include "parser.h"

// Константы сообщений
#define WM_TRAYICON (WM_USER + 100)

// ID элементов меню
#define ID_MENU_EXIT 1001
#define ID_MENU_TOGGLE 1002
#define ID_MENU_COMMAND_BASE 2000
#define ID_MENU_MODE_BASE 3000

// Структура приложения
typedef struct {
    HWND hwnd;
    HINSTANCE hInstance;
    NOTIFYICONDATA nid;

    HICON hIconNormal;    // normal.ico - пауза
    HICON hIconRun;       // run.ico - работает
    
    HMENU hMainMenu;
    HMENU hCommandsMenu;
    HMENU hModesMenu;
    
    Command* commands;     // Теперь используем новую структуру Command
    int command_count;
    
    int is_running;
    int current_command;
    int current_mode;
} AppState;

// Прототипы функций
void app_init(HINSTANCE hInstance);
void app_cleanup(void);
int app_load_config(void);
void app_free_config(void);

void tray_init(HWND hwnd);
void tray_show_menu(void);
void tray_cleanup(void);
void tray_update_tip(void);
void tray_update_menu_state(void);
void tray_update_icon(void);
void tray_update_state(void);

HMENU create_commands_menu(void);
HMENU create_modes_menu(void);

extern AppState app;

#endif // APP_H