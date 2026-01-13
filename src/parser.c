#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>

// Локальная функция для трима строки
static void trim_whitespace(wchar_t* str) {
    if (!str) return;
    
    int len = wcslen(str);
    while (len > 0 && (str[len-1] == L' ' || str[len-1] == L'\t' || 
                       str[len-1] == L'\n' || str[len-1] == L'\r')) {
        str[len-1] = L'\0';
        len--;
    }
    
    wchar_t* start = str;
    while (*start == L' ' || *start == L'\t') {
        start++;
    }
    
    if (start != str) {
        wmemmove(str, start, wcslen(start) + 1);
    }
}

// Извлечение значения из строки key=value
static void extract_key_value(const wchar_t* line, wchar_t* key, wchar_t* value, size_t buffer_size) {
    if (!line || buffer_size == 0) {
        if (key) key[0] = L'\0';
        if (value) value[0] = L'\0';
        return;
    }
    
    const wchar_t* equals = wcschr(line, L'=');
    if (!equals) {
        if (key) {
            wcscpy(key, line);
            trim_whitespace(key);
        }
        if (value) value[0] = L'\0';
        return;
    }
    
    // Копируем ключ
    if (key) {
        size_t key_len = equals - line;
        if (key_len >= buffer_size) key_len = buffer_size - 1;
        wcsncpy(key, line, key_len);
        key[key_len] = L'\0';
        trim_whitespace(key);
    }
    
    // Копируем значение
    if (value) {
        const wchar_t* val_start = equals + 1;
        wcscpy(value, val_start);
        trim_whitespace(value);
    }
}

// Разделение строки режимов по точкам с запятой (ручная реализация)
static void split_modes(const wchar_t* modes_str, Command* cmd) {
    if (!modes_str || !cmd || modes_str[0] == L'\0') return;
    
    // Считаем количество режимов
    int count = 1;
    const wchar_t* p = modes_str;
    while (*p) {
        if (*p == L';') {
            count++;
        }
        p++;
    }
    
    // Выделяем временный массив для указателей на режимы
    const wchar_t** temp_modes = (const wchar_t**)malloc(count * sizeof(const wchar_t*));
    if (!temp_modes) return;
    
    // Разделяем строку
    int index = 0;
    const wchar_t* start = modes_str;
    p = modes_str;
    
    while (1) {
        if (*p == L';' || *p == L'\0') {
            // Сохраняем начало режима
            temp_modes[index] = start;
            
            // Выделяем память для режима
            size_t len = p - start;
            cmd->modes = (wchar_t**)realloc(cmd->modes, (cmd->mode_count + 1) * sizeof(wchar_t*));
            if (!cmd->modes) {
                free(temp_modes);
                return;
            }
            
            cmd->modes[cmd->mode_count] = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
            if (!cmd->modes[cmd->mode_count]) {
                free(temp_modes);
                return;
            }
            
            // Копируем режим
            wcsncpy(cmd->modes[cmd->mode_count], start, len);
            cmd->modes[cmd->mode_count][len] = L'\0';
            trim_whitespace(cmd->modes[cmd->mode_count]);
            
            cmd->mode_count++;
            index++;
            
            if (*p == L'\0') break;
            
            start = p + 1;
        }
        p++;
    }
    
    free(temp_modes);
}

// Парсинг файла конфигурации
ParserResult* parse_config_file(const wchar_t* filename) {
    setlocale(LC_ALL, "");
    
    FILE* file = _wfopen(filename, L"r, ccs=UTF-8");
    if (!file) {
        file = _wfopen(filename, L"r");
        if (!file) {
            return NULL;
        }
    }
    
    ParserResult* result = (ParserResult*)malloc(sizeof(ParserResult));
    if (!result) {
        fclose(file);
        return NULL;
    }
    
    result->commands = NULL;
    result->command_count = 0;
    
    wchar_t line[1024];
    Command* current_command = NULL;
    int in_command_section = 0;
    
    while (fgetws(line, sizeof(line)/sizeof(wchar_t), file)) {
        trim_whitespace(line);
        
        // Пропускаем пустые строки и комментарии
        if (line[0] == L'\0' || line[0] == L'#') {
            continue;
        }
        
        // Проверяем начало новой секции команды
        if (line[0] == L'[' && line[wcslen(line)-1] == L']') {
            // Начинаем новую секцию
            in_command_section = 1;
            
            // Выделяем память для новой команды
            Command* new_commands = (Command*)realloc(
                result->commands, 
                (result->command_count + 1) * sizeof(Command)
            );
            
            if (!new_commands) {
                free_parser_result(result);
                fclose(file);
                return NULL;
            }
            
            result->commands = new_commands;
            current_command = &result->commands[result->command_count];
            
            // Инициализируем новую команду
            memset(current_command, 0, sizeof(Command));
            
            // Извлекаем имя команды из скобок
            size_t name_len = wcslen(line) - 2; // минус [ и ]
            wcsncpy(current_command->name, line + 1, name_len);
            current_command->name[name_len] = L'\0';
            trim_whitespace(current_command->name);
            
            result->command_count++;
            continue;
        }
        
        // Если мы внутри секции команды, парсим ключи
        if (in_command_section && current_command) {
            wchar_t key[256];
            wchar_t value[1024];
            
            extract_key_value(line, key, value, sizeof(key)/sizeof(wchar_t));
            
            if (wcscmp(key, L"command") == 0) {
                wcscpy(current_command->command, value);
            }
            else if (wcscmp(key, L"modes") == 0) {
                split_modes(value, current_command);
            }
            // Игнорируем неизвестные ключи
        }
    }
    
    fclose(file);
    return result;
}

// Освобождение памяти
void free_parser_result(ParserResult* result) {
    if (!result) return;
    
    for (int i = 0; i < result->command_count; i++) {
        // Освобождаем режимы
        for (int j = 0; j < result->commands[i].mode_count; j++) {
            if (result->commands[i].modes[j]) {
                free(result->commands[i].modes[j]);
            }
        }
        if (result->commands[i].modes) {
            free(result->commands[i].modes);
        }
    }
    
    if (result->commands) {
        free(result->commands);
    }
    
    free(result);
}