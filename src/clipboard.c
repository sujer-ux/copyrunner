#include "clipboard.h"
#include "app.h"
#include <stdio.h>

// Статическая переменная для отслеживания состояния
static int clipboard_active = 0;

// Инициализация перехватчика буфера обмена
int clipboard_init(HWND hwnd) {
    wprintf(L"Инициализация перехватчика буфера обмена...\n");
    
    // Регистрируем окно как слушателя изменений буфера обмена
    // AddClipboardFormatListener доступен начиная с Windows Vista
    if (!AddClipboardFormatListener(hwnd)) {
        DWORD error = GetLastError();
        wprintf(L"ОШИБКА: Не удалось зарегистрировать слушателя буфера обмена. Код ошибки: %lu\n", error);
        
        // Пробуем старый способ для Windows XP
        if (!SetClipboardViewer(hwnd)) {
            wprintf(L"ОШИБКА: Не удалось установить viewer буфера обмена\n");
            return 0;
        }
        wprintf(L"Использую SetClipboardViewer (старый метод)\n");
    } else {
        wprintf(L"Использую AddClipboardFormatListener (новый метод)\n");
    }
    
    clipboard_active = 1;
    wprintf(L"Перехватчик буфера обмена инициализирован успешно\n");
    return 1;
}

// Остановка перехватчика
void clipboard_cleanup(void) {
    wprintf(L"Очистка перехватчика буфера обмена...\n");
    
    if (clipboard_active) {
        // Нам нужно удалить слушателя, но для этого нужен HWND
        // Будем делать это в основном коде при наличии HWND
        clipboard_active = 0;
    }
    
    wprintf(L"Перехватчик буфера обмена остановлен\n");
}

// Получение текста из буфера обмена
static int get_clipboard_text(wchar_t* buffer, int buffer_size) {
    if (!OpenClipboard(NULL)) {
        wprintf(L"ОШИБКА: Не удалось открыть буфер обмена\n");
        return 0;
    }
    
    // Пробуем получить Unicode текст
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (!hData) {
        // Пробуем ANSI текст
        hData = GetClipboardData(CF_TEXT);
        if (!hData) {
            wprintf(L"Буфер обмена не содержит текста\n");
            CloseClipboard();
            return 0;
        }
        
        // Конвертируем ANSI в Unicode
        char* ansi_text = (char*)GlobalLock(hData);
        if (ansi_text) {
            int needed = MultiByteToWideChar(CP_ACP, 0, ansi_text, -1, NULL, 0);
            if (needed > 0 && needed < buffer_size) {
                MultiByteToWideChar(CP_ACP, 0, ansi_text, -1, buffer, buffer_size);
                GlobalUnlock(hData);
                CloseClipboard();
                return 1;
            }
            GlobalUnlock(hData);
        }
    } else {
        // Unicode текст
        wchar_t* unicode_text = (wchar_t*)GlobalLock(hData);
        if (unicode_text) {
            wcsncpy(buffer, unicode_text, buffer_size - 1);
            buffer[buffer_size - 1] = L'\0';
            GlobalUnlock(hData);
            CloseClipboard();
            return 1;
        }
    }
    
    CloseClipboard();
    return 0;
}

// Подстановка параметров в команду
static void build_final_command(const wchar_t* template_cmd, 
                                const wchar_t* mode, 
                                const wchar_t* text, 
                                wchar_t* output, 
                                int output_size) {
    wchar_t buffer[4096];
    wcscpy(buffer, template_cmd);
    
    // Заменяем %mode на режим
    wchar_t* pos = wcsstr(buffer, L"%mode");
    if (pos) {
        wchar_t temp[4096];
        // Копируем часть до %mode
        int prefix_len = pos - buffer;
        wcsncpy(temp, buffer, prefix_len);
        temp[prefix_len] = L'\0';
        
        // Добавляем режим
        wcscat(temp, mode);
        
        // Добавляем часть после %mode
        wcscat(temp, pos + 5); // +5 для пропуска "%mode"
        
        wcscpy(buffer, temp);
    }
    
    // Заменяем %text на текст
    pos = wcsstr(buffer, L"%text");
    if (pos) {
        wchar_t temp[4096];
        int prefix_len = pos - buffer;
        wcsncpy(temp, buffer, prefix_len);
        temp[prefix_len] = L'\0';
        
        wcscat(temp, text);
        wcscat(temp, pos + 5); // +5 для пропуска "%text"
        
        wcscpy(buffer, temp);
    }
    
    wcsncpy(output, buffer, output_size - 1);
    output[output_size - 1] = L'\0';
}

// Выполнение команды
static void execute_command(const wchar_t* command) {
    wprintf(L"Выполняю команду: %ls\n", command);
    
    // Конвертируем Unicode в ANSI для system()
    char ansi_cmd[4096];
    WideCharToMultiByte(CP_ACP, 0, command, -1, ansi_cmd, sizeof(ansi_cmd), NULL, NULL);
    
    // Исполняем команду через system()
    int result = system(ansi_cmd);
    wprintf(L"Команда выполнена. Результат: %d\n", result);
}

// Обработчик события обновления буфера обмена
void process_clipboard_update(void) {
    if (!clipboard_active) {
        wprintf(L"Перехватчик не активен, игнорирую событие\n");
        return;
    }
    
    if (!app.is_running) {
        wprintf(L"Отслеживание остановлено, игнорирую событие\n");
        return;
    }
    
    wprintf(L"=== ОБРАБОТКА СОБЫТИЯ БУФЕРА ОБМЕНА ===\n");
    
    // Проверяем, что у нас есть команды
    if (app.command_count == 0) {
        wprintf(L"ОШИБКА: Нет доступных команд\n");
        return;
    }
    
    if (app.current_command < 0 || app.current_command >= app.command_count) {
        wprintf(L"ОШИБКА: Неверный индекс текущей команды: %d\n", app.current_command);
        return;
    }
    
    Command* cmd = &app.commands[app.current_command];
    
    if (cmd->mode_count == 0) {
        wprintf(L"ОШИБКА: У команды '%ls' нет режимов\n", cmd->name);
        return;
    }
    
    if (app.current_mode < 0 || app.current_mode >= cmd->mode_count) {
        wprintf(L"ОШИБКА: Неверный индекс текущего режима: %d\n", app.current_mode);
        return;
    }
    
    // Получаем текст из буфера обмена
    wchar_t clipboard_text[4096];
    if (!get_clipboard_text(clipboard_text, sizeof(clipboard_text)/sizeof(wchar_t))) {
        wprintf(L"Не удалось получить текст из буфера обмена\n");
        return;
    }
    
    wprintf(L"Текст из буфера обмена: %ls\n", clipboard_text);
    wprintf(L"Текущая команда: %ls\n", cmd->name);
    wprintf(L"Команда выполнения: %ls\n", cmd->command);
    wprintf(L"Текущий режим: %ls\n", cmd->modes[app.current_mode]);
    
    // Формируем финальную команду
    wchar_t final_command[4096];
    build_final_command(cmd->command, 
                       cmd->modes[app.current_mode], 
                       clipboard_text, 
                       final_command, 
                       sizeof(final_command)/sizeof(wchar_t));
    
    wprintf(L"Финальная команда: %ls\n", final_command);
    
    // Выполняем команду
    execute_command(final_command);
    
    wprintf(L"=== ОБРАБОТКА ЗАВЕРШЕНА ===\n\n");
}

// Проверка, активен ли перехватчик
int clipboard_is_active(void) {
    return clipboard_active;
}