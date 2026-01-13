#ifndef HOTKEY_H
#define HOTKEY_H

#include <windows.h>

// Инициализация глобальных горячих клавиш
int hotkey_init(HWND hwnd);

// Очистка горячих клавиш
void hotkey_cleanup(void);

// Обработчик сообщений горячих клавиш
void handle_hotkey(WPARAM wParam);

#endif // HOTKEY_H