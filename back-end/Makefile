ifeq ($(OS),Windows_NT)
ifneq ($(strip $(MSYSTEM)$(MINGW_PREFIX)),)
BUILD_DIR = build/mingw
CMAKE_BUILD_FLAGS =
SIMSO_BIN = $(BUILD_DIR)/simso.exe
SERVER_BIN = $(BUILD_DIR)/server.exe
TESTS_BIN = $(BUILD_DIR)/simso_tests.exe
else
BUILD_DIR = build/msvc
CMAKE_BUILD_FLAGS = --config Release
SIMSO_BIN = $(firstword $(wildcard $(BUILD_DIR)/Release/simso.exe $(BUILD_DIR)/simso.exe) $(BUILD_DIR)/Release/simso.exe)
TESTS_BIN = $(firstword $(wildcard $(BUILD_DIR)/Release/simso_tests.exe $(BUILD_DIR)/simso_tests.exe) $(BUILD_DIR)/Release/simso_tests.exe)
SERVER_BIN = $(firstword $(wildcard $(BUILD_DIR)/Release/server.exe $(BUILD_DIR)/server.exe) $(BUILD_DIR)/Release/server.exe)
endif
else
BUILD_DIR = build/linux
CMAKE_BUILD_FLAGS = -j
SIMSO_BIN = $(BUILD_DIR)/simso
SERVER_BIN = $(BUILD_DIR)/server
TESTS_BIN = $(BUILD_DIR)/simso_tests
endif

# compila de forma incremental (as dependências são baixadas só na primeira vez)
compile:
	cmake -B $(BUILD_DIR) -S . -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD_DIR) $(CMAKE_BUILD_FLAGS)

test: compile
	$(TESTS_BIN)

# roda os casos de casos/ com todos os algoritmos e grava as saídas em out/
casos: compile
	sh ../scripts/comparar_todos.sh $(SIMSO_BIN)

# Gantt e métricas esperados de cada algoritmo em cada caso, em resultados/
esperados: compile
	python3 ../scripts/gerar_esperados.py $(SIMSO_BIN)

# servidor da interface web em http://127.0.0.1:8080
run: compile
	$(SERVER_BIN)

all:
	$(MAKE) compile
	$(MAKE) test

clean:
	cmake -E rm -rf build

.PHONY: compile test casos esperados run all clean
