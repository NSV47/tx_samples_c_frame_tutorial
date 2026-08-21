# Переменные для удобства
CC = gcc
CFLAGS = -Wall
LDFLAGS = -lm -lc -luhd -lliquid

# Имя исполняемого файла
TARGET = build/tx_samples
SOURCE = tx_samples_c.c

# Параметры запуска по умолчанию
RUN_ARGS = -f 433.92e6 -r 3.2e6 -g 60 -n 200000 -v

# Цель по умолчанию (сборка)
all: $(TARGET)

# Сборка
$(TARGET): $(SOURCE)
	mkdir -p build
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

# Очистка
clean:
	rm -f $(TARGET)

# Запуск (зависит от сборки)
run: $(TARGET)
	./$(TARGET) $(RUN_ARGS)

# Запуск с пользовательскими параметрами (пример: make run ARGS="-f 100e6 -r 1e6")
run-args: $(TARGET)
	./$(TARGET) $(ARGS)

# Защита от случайного запуска с файлом по имени clean/all/run
.PHONY: all clean run run-args

# Дополнительные улучшения (опционально):
# Если хочешь автоматически создавать папку build при очистке, можно добавить:
# clean:
# 	rm -rf build

# Или если хочешь видеть все команды при выполнении (для отладки), добавь в начало:
# VERBOSE = 1
# ifeq ($(VERBOSE),1)
#   Q =
# else
#   Q = @
# endif
# И тогда используй $(Q) перед командами, например:
# $(TARGET): $(SOURCE)
# 	$(Q)mkdir -p build
# 	$(Q)$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)