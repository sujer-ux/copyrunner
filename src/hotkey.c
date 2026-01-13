#include "hotkey.h"
#include "app.h"
#include <stdio.h>

// ID для горячих клавиш
#define HOTKEY_TOGGLE 1

// Инициализация глобальных горячих клавиш
int hotkey_init(HWND hwnd) {
    wprintf(L"Регистрирую горячие клавиши...\n");
    
    // Alt+C
    if (RegisterHotKey(hwnd, HOTKEY_TOGGLE, MOD_ALT, 0x43)) {
        wprintf(L"Зарегистрирована горячая клавиша: Alt+C\n");
        return 1;
    }
    
    DWORD error = GetLastError();
    wprintf(L"ОШИБКА: Не удалось зарегистрировать Alt+C. Код ошибки: %lu\n", error);
    return 0;
}

// Очистка горячих клавиш
void hotkey_cleanup(void) {
    wprintf(L"Очистка горячих клавиш...\n");
    // При уничтожении окна горячие клавиши автоматически удаляются
}

// Обработчик сообщений горячих клавиш
void handle_hotkey(WPARAM wParam) {
    switch (wParam) {
        case HOTKEY_TOGGLE:
            wprintf(L"Сработала горячая клавиша\n");
            app.is_running = !app.is_running;
            
            // Обновляем подсказку в трее
            tray_update_state();
            
            wprintf(L"Отслеживание %ls\n", app.is_running ? L"запущено" : L"остановлено");
            break;
    }
}