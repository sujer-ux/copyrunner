#ifndef CLIPBOARD_H
#define CLIPBOARD_H

#include <windows.h>

// Инициализация перехватчика буфера обмена
int clipboard_init(HWND hwnd);

// Остановка перехватчика
void clipboard_cleanup(void);

// Обработчик события обновления буфера обмена
void process_clipboard_update(void);

// Проверка, активен ли перехватчик
int clipboard_is_active(void);

#endif // CLIPBOARD_H