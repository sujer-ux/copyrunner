CC = gcc
CFLAGS = -Wall -Wextra -O2 -DUNICODE -D_UNICODE
CFLAGS_REL = -Wall -Wextra -O2 -DUNICODE -D_UNICODE -mwindows
TARGET = build/copyrunner.exe
SRC = src/main.c src/app.c src/tray.c src/parser.c src/clipboard.c src/hotkey.c
RES = build/resources.o

# Создаем папки
$(shell mkdir build 2>nul)
$(shell mkdir res 2>nul)

all: $(TARGET)

$(TARGET): $(SRC) $(RES)
	$(CC) $(CFLAGS) -o $@ $(SRC) $(RES) -luser32 -lshell32 -lkernel32

$(RES): resources.rc res/normal.ico res/run.ico
	windres resources.rc -O coff -o $(RES)

# Release версия без консоли
rel: CFLAGS := $(CFLAGS_REL)
rel: $(TARGET)

run: $(TARGET)
	$(TARGET)

run-rel: rel
	$(TARGET)

kill:
	taskkill /F /IM copyrunner.exe 2>nul

rebuild: kill all