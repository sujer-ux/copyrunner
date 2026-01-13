#include "app.h"
#include <stdio.h>

// Получить путь к каталогу с исполняемым файлом
static void get_exe_directory(wchar_t* buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) return;
    
    GetModuleFileNameW(NULL, buffer, (DWORD)buffer_size);
    
    // Находим последний слеш или обратный слеш
    wchar_t* last_slash = wcsrchr(buffer, L'\\');
    if (!last_slash) {
        last_slash = wcsrchr(buffer, L'/');
    }
    
    if (last_slash) {
        *(last_slash + 1) = L'\0';  // Обрезаем после последнего слеша
    } else {
        buffer[0] = L'\0';  // Если слешей нет, оставляем пустую строку
    }
}

// Загрузка конфигурации
int app_load_config(void) {
    app_free_config();
    
    wchar_t exe_dir[MAX_PATH];
    get_exe_directory(exe_dir, MAX_PATH);
    
    wchar_t config_path[MAX_PATH];
    wcscpy(config_path, exe_dir);
    wcscat(config_path, L"config.txt");
    
    wprintf(L"Загружаю конфиг из: %ls\n", config_path);
    
    ParserResult* result = parse_config_file(config_path);
    if (!result) {
        wcscpy(config_path, L"config.txt");
        wprintf(L"Пробую загрузить из: %ls\n", config_path);
        result = parse_config_file(config_path);
        
        if (!result) {
            wprintf(L"ОШИБКА: Не удалось загрузить config.txt\n");
            return 0;
        }
    }
    
    wprintf(L"Конфиг загружен. Команд: %d\n", result->command_count);
    
    app.command_count = result->command_count;
    
    if (app.command_count > 0) {
        app.commands = (Command*)malloc(app.command_count * sizeof(Command));
        if (!app.commands) {
            wprintf(L"ОШИБКА: Не удалось выделить память для команд\n");
            free_parser_result(result);
            return 0;
        }
        
        for (int i = 0; i < app.command_count; i++) {
            // Копируем команду
            wcsncpy(app.commands[i].name, result->commands[i].name, 
                   sizeof(app.commands[i].name)/sizeof(wchar_t) - 1);
            app.commands[i].name[sizeof(app.commands[i].name)/sizeof(wchar_t) - 1] = L'\0';
            
            wcsncpy(app.commands[i].command, result->commands[i].command,
                   sizeof(app.commands[i].command)/sizeof(wchar_t) - 1);
            app.commands[i].command[sizeof(app.commands[i].command)/sizeof(wchar_t) - 1] = L'\0';
            
            // Копируем режимы
            app.commands[i].mode_count = result->commands[i].mode_count;
            app.commands[i].modes = NULL;
            
            if (app.commands[i].mode_count > 0) {
                app.commands[i].modes = (wchar_t**)malloc(app.commands[i].mode_count * sizeof(wchar_t*));
                if (!app.commands[i].modes) {
                    for (int j = 0; j < i; j++) {
                        if (app.commands[j].modes) {
                            for (int k = 0; k < app.commands[j].mode_count; k++) {
                                free(app.commands[j].modes[k]);
                            }
                            free(app.commands[j].modes);
                        }
                    }
                    free(app.commands);
                    free_parser_result(result);
                    return 0;
                }
                
                for (int j = 0; j < app.commands[i].mode_count; j++) {
                    app.commands[i].modes[j] = _wcsdup(result->commands[i].modes[j]);
                    if (!app.commands[i].modes[j]) {
                        // Освобождаем уже выделенное
                        for (int k = 0; k < j; k++) {
                            free(app.commands[i].modes[k]);
                        }
                        free(app.commands[i].modes);
                        for (int l = 0; l < i; l++) {
                            if (app.commands[l].modes) {
                                for (int k = 0; k < app.commands[l].mode_count; k++) {
                                    free(app.commands[l].modes[k]);
                                }
                                free(app.commands[l].modes);
                            }
                        }
                        free(app.commands);
                        free_parser_result(result);
                        return 0;
                    }
                }
            }
            
            wprintf(L"Команда %d: '%ls'\n", i, app.commands[i].name);
            wprintf(L"  Command: %ls\n", app.commands[i].command);
            wprintf(L"  Режимов: %d\n", app.commands[i].mode_count);
            for (int j = 0; j < app.commands[i].mode_count; j++) {
                wprintf(L"    - %ls\n", app.commands[i].modes[j]);
            }
        }
    }
    
    free_parser_result(result);
    return 1;
}

// Очистка данных конфига
void app_free_config(void) {
    if (!app.commands) return;
    
    for (int i = 0; i < app.command_count; i++) {
        if (app.commands[i].modes) {
            for (int j = 0; j < app.commands[i].mode_count; j++) {
                if (app.commands[i].modes[j]) {
                    free(app.commands[i].modes[j]);
                }
            }
            free(app.commands[i].modes);
        }
    }
    
    free(app.commands);
    app.commands = NULL;
    app.command_count = 0;
}

// Инициализация приложения
void app_init(HINSTANCE hInstance) {
    app.hInstance = hInstance;
    app.is_running = 1;
    
    // Инициализация меню
    app.hMainMenu = NULL;
    app.hCommandsMenu = NULL;
    app.hModesMenu = NULL;
    
    // Инициализация данных команд
    app.commands = NULL;
    app.command_count = 0;

    // Инициализация иконок
    app.hIconNormal = NULL;
    app.hIconRun = NULL;
    
    // Начальные значения
    app.current_command = 0;
    app.current_mode = 0;
    
    // Загружаем иконки из ресурсов или файлов
    app.hIconRun = (HICON)LoadImage(NULL, L"res/run.ico", IMAGE_ICON, 
                                    0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
    app.hIconNormal = (HICON)LoadImage(NULL, L"res/normal.ico", IMAGE_ICON, 
                                       0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE);
    
    // Если не загрузились из файлов, пробуем загрузить стандартные
    if (!app.hIconRun) {
        app.hIconRun = LoadIcon(NULL, IDI_APPLICATION);
        wprintf(L"Не удалось загрузить run.ico, использую стандартную иконку\n");
    } else {
        wprintf(L"Иконка run.ico загружена\n");
    }
    
    if (!app.hIconNormal) {
        app.hIconNormal = LoadIcon(NULL, IDI_APPLICATION);
        wprintf(L"Не удалось загрузить normal.ico, использую стандартную иконку\n");
    } else {
        wprintf(L"Иконка normal.ico загружена\n");
    }

    // Загружаем конфиг
    if (!app_load_config()) {
        wprintf(L"Конфиг не загружен. Создаю тестовые данные...\n");
    
        app.command_count = 1;
        app.commands = (Command*)malloc(sizeof(Command));
        if (app.commands) {
            memset(app.commands, 0, sizeof(Command));
            wcscpy(app.commands[0].name, L"echo");
            wcscpy(app.commands[0].command, L"echo %mode %text");
            app.commands[0].mode_count = 3;
            app.commands[0].modes = (wchar_t**)malloc(3 * sizeof(wchar_t*));
            if (app.commands[0].modes) {
                app.commands[0].modes[0] = _wcsdup(L"стандартный");
                app.commands[0].modes[1] = _wcsdup(L"быстрый");
                app.commands[0].modes[2] = _wcsdup(L"безопасный");
            }
        }   
    }
    
    // Проверяем, что у нас есть хотя бы одна команда и у нее есть режимы
    if (app.command_count == 0 || 
        app.current_command >= app.command_count ||
        app.commands[app.current_command].mode_count == 0) {
        app.current_command = 0;
        app.current_mode = 0;
    }
}

// Очистка ресурсов
void app_cleanup(void) {
    wprintf(L"=== CopyRunner Завершение ===\n");
    app_free_config();
    
    // Освобождаем иконки (только если загружены из файлов)
    if (app.hIconRun && app.hIconRun != LoadIcon(NULL, IDI_APPLICATION)) {
        DestroyIcon(app.hIconRun);
    }
    if (app.hIconNormal && app.hIconNormal != LoadIcon(NULL, IDI_APPLICATION)) {
        DestroyIcon(app.hIconNormal);
    }
    
    FreeConsole();
}