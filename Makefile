# Makefile Universal para Prácticas de Sistemas Operativos
# Soporta múltiples prácticas automáticamente (hasta actividad 5)

# Compilador y flags
CXX = g++
CXXFLAGS = -O2 -std=gnu++17 -Wall -Wextra -pthread
CXXFLAGS_DEBUG = -g -O0 -std=gnu++17 -Wall -Wextra -pthread -DDEBUG
CXXFLAGS_TSAN = -O1 -g -std=gnu++17 -Wall -Wextra -pthread -fsanitize=thread

# Directorios
SRCDIR = src
INCDIR = include
BINDIR = bin
OBJDIR = obj

# Detectar automáticamente las actividades disponibles
ACTIVITIES = $(patsubst $(SRCDIR)/actividad%.cpp,%,$(wildcard $(SRCDIR)/actividad*.cpp))

# Generar targets para cada actividad
ACTIVITY_TARGETS = $(addprefix $(BINDIR)/actividad, $(ACTIVITIES))
ACTIVITY_DEBUG_TARGETS = $(addprefix $(BINDIR)/actividad, $(addsuffix _debug, $(ACTIVITIES)))
ACTIVITY_TSAN_TARGETS = $(addprefix $(BINDIR)/actividad, $(addsuffix _tsan, $(ACTIVITIES)))

# Aliases cortos para las prácticas
P1_TARGET = $(BINDIR)/actividad1
P2_TARGET = $(BINDIR)/actividad2
P3_TARGET = $(BINDIR)/actividad3
P4_TARGET = $(BINDIR)/actividad4
P5_TARGET = $(BINDIR)/actividad5

# Target principal
.PHONY: all clean debug tsan test install help p1 p2 p3 p4 p5 list

all: $(ACTIVITY_TARGETS)
	@echo "=== Compilación completada ==="
	@echo "Actividades compiladas:"
	@for activity in $(ACTIVITIES); do \
		echo "  - Actividad $$activity: $(BINDIR)/actividad$$activity"; \
	done

# Crear directorios si no existen
$(OBJDIR):
	mkdir -p $(OBJDIR)

$(BINDIR):
	mkdir -p $(BINDIR)

# Compilación de cada actividad
$(BINDIR)/actividad%: $(SRCDIR)/actividad%.cpp | $(BINDIR)
	$(CXX) $(CXXFLAGS) -I$(INCDIR) $< -o $@
	@echo "Compilada: Actividad $* -> $@"

# Targets para debugging
debug: $(ACTIVITY_DEBUG_TARGETS)

$(BINDIR)/actividad%_debug: $(SRCDIR)/actividad%.cpp | $(BINDIR)
	$(CXX) $(CXXFLAGS_DEBUG) -I$(INCDIR) $< -o $@
	@echo "Debug compilado: Actividad $* -> $@"

# Targets con ThreadSanitizer
tsan: $(ACTIVITY_TSAN_TARGETS)

$(BINDIR)/actividad%_tsan: $(SRCDIR)/actividad%.cpp | $(BINDIR)
	$(CXX) $(CXXFLAGS_TSAN) -I$(INCDIR) $< -o $@
	@echo "TSan compilado: Actividad $* -> $@"

# Aliases para prácticas específicas
p1: $(P1_TARGET)
	@echo "Práctica 1 lista: $<"

p2: $(P2_TARGET)
	@echo "Práctica 2 lista: $<"

p3: $(P3_TARGET)
	@echo "Práctica 3 lista: $<"

p4: $(P4_TARGET)
	@echo "Práctica 4 lista: $<"

p5: $(P5_TARGET)
	@echo "Práctica 5 lista: $<"

# Listar actividades disponibles
list:
	@echo "=== Actividades Detectadas ==="
	@if [ -n "$(ACTIVITIES)" ]; then \
		for activity in $(ACTIVITIES); do \
			echo "  - Actividad $$activity: $(SRCDIR)/actividad$$activity.cpp"; \
		done; \
	else \
		echo "  No se encontraron actividades en $(SRCDIR)/"; \
	fi

# Tests básicos
test-p1: $(P1_TARGET)
	@if [ -f "$(P1_TARGET)" ]; then \
		echo "=== Tests Práctica 1 ==="; \
		./$(P1_TARGET) 4 10000; \
	else \
		echo "Práctica 1 no encontrada."; \
	fi

test-p2: $(P2_TARGET)
	@if [ -f "$(P2_TARGET)" ]; then \
		echo "=== Tests Práctica 2 ==="; \
		./$(P2_TARGET) 16 10000; \
	else \
		echo "Práctica 2 no encontrada."; \
	fi

test-p3: $(P3_TARGET)
	@if [ -f "$(P3_TARGET)" ]; then \
		echo "=== Tests Práctica 3 ==="; \
		./$(P3_TARGET) 4 90 100000; \
	else \
		echo "Práctica 3 no encontrada."; \
	fi

test-p4: $(P4_TARGET)
	@if [ -f "$(P4_TARGET)" ]; then \
		echo "=== Tests Práctica 4 ==="; \
		./$(P4_TARGET); \
	else \
		echo "Práctica 4 no encontrada."; \
	fi

test-p5: $(P5_TARGET)
	@if [ -f "$(P5_TARGET)" ]; then \
		echo "=== Tests Práctica 5 ==="; \
		./$(P5_TARGET); \
	else \
		echo "Práctica 5 no encontrada."; \
	fi

# Test general
test: $(ACTIVITY_TARGETS)
	@echo "=== Ejecutando tests de todas las actividades ==="
	@if [ -f "$(P1_TARGET)" ]; then $(MAKE) test-p1; fi
	@if [ -f "$(P2_TARGET)" ]; then $(MAKE) test-p2; fi
	@if [ -f "$(P3_TARGET)" ]; then $(MAKE) test-p3; fi
	@if [ -f "$(P4_TARGET)" ]; then $(MAKE) test-p4; fi
	@if [ -f "$(P5_TARGET)" ]; then $(MAKE) test-p5; fi

# Benchmarks para P3
benchmark-p3: $(P3_TARGET)
	@if [ -f "$(P3_TARGET)" ]; then \
		echo "=== Benchmarks P3 - Lectores/Escritores ==="; \
		./$(P3_TARGET) 8 90 1000000; \
		./$(P3_TARGET) 8 70 1000000; \
		./$(P3_TARGET) 8 50 1000000; \
	else \
		echo "Práctica 3 no encontrada"; \
	fi

# Limpieza
clean:
	rm -rf $(OBJDIR)
	rm -rf $(BINDIR)
	@echo "Archivos eliminados"

# Ayuda
help:
	@echo "=== Makefile para Prácticas SO ==="
	@echo "Targets: all p1 p2 p3 p4 p5 test clean help"
	@echo "Ejemplo: make p3 && ./bin/actividad3 8 90 1000000"

.DEFAULT_GOAL = all