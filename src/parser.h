#ifndef PARSER_H
#define PARSER_H

#include <wchar.h>

// Структура для команды
typedef struct {
    wchar_t name[256];          // Имя команды
    wchar_t command[1024];      // Команда для выполнения
    wchar_t** modes;            // Массив режимов (указателей)
    int mode_count;             // Количество режимов
} Command;

// Структура для результата парсинга
typedef struct {
    Command* commands;          // Массив команд
    int command_count;          // Количество команд
} ParserResult;

// Функции
ParserResult* parse_config_file(const wchar_t* filename);
void free_parser_result(ParserResult* result);

#endif // PARSER_H