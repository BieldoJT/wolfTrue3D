NAME = wolf

COMPILER = c++
CXXFLAGS = -std=c++14
# GLM é header vendido. SDL2 e OpenGL ficam no sistema (make deps).
INCLUDES = -Iinclude -I. -Ithird_party/glm
SRC_DIR = src
# Biblioteca de formato de mapa: só biblioteca padrão, compartilhada por jogo, mapcheck e editor.
MAP_FILES = map/map_data.cpp \
	map/map_messages.cpp \
	map/map_parser.cpp \
	map/map_validator.cpp \
	map/catalog.cpp \
	map/map_writer.cpp \
	map/map_files.cpp
MAP_SRC = $(addprefix $(SRC_DIR)/, $(MAP_FILES))
SRC_FILES = main.cpp glad.c stb_image.cpp \
	$(MAP_FILES) \
	platform/window.cpp \
	platform/input.cpp \
	platform/audio.cpp \
	render/shader.cpp \
	render/mesh.cpp \
	render/texture.cpp \
	game/scene.cpp \
	game/map_grid.cpp \
	game/combat.cpp \
	game/ballistics.cpp \
	game/systems/camera_system.cpp \
	game/systems/map_build_system.cpp \
	game/systems/render_system.cpp \
	game/systems/interaction_system.cpp \
	game/systems/door_system.cpp \
	game/systems/pickup_system.cpp \
	game/systems/weapon_system.cpp \
	game/systems/enemy_system.cpp \
	game/systems/history_system.cpp \
	ui/pixel_text.cpp \
	ui/hud.cpp \
	ui/options_menu.cpp \
	ui/map_menu.cpp \
	app/settings.cpp \
	app/app.cpp
SRC = $(addprefix $(SRC_DIR)/, $(SRC_FILES))

# Editor de mapas (segundo executável): reaproveita a biblioteca de mapa, a janela, o render e a fonte.
EDITOR = wolf-editor
EDITOR_FILES = editor/editor_main.cpp \
	editor/editor_app.cpp \
	editor/editor_document.cpp \
	editor/editor_input.cpp \
	editor/editor_ui.cpp \
	editor/editor_files.cpp \
	glad.c stb_image.cpp \
	$(MAP_FILES) \
	platform/window.cpp \
	render/shader.cpp \
	render/mesh.cpp \
	render/texture.cpp \
	ui/pixel_text.cpp
EDITOR_SRC = $(addprefix $(SRC_DIR)/, $(EDITOR_FILES))

.PHONY: all clean re deps deps-win win test editor

all: $(NAME) $(EDITOR)

editor: $(EDITOR)

deps:
	bash scripts/setup-deps.sh

# Build para Windows (cross-compile com MinGW a partir do Linux/WSL).
# Gera wolf.exe + SDL2.dll na raiz; rode no Windows com data/, maps/ e shaders/ ao lado.
WIN_CXX = x86_64-w64-mingw32-g++
WIN_SDL = third_party/SDL2-win/x86_64-w64-mingw32
WIN_EXE = $(NAME).exe

deps-win:
	bash scripts/setup-deps-win.sh

win: $(SRC) $(EDITOR_SRC)
	@if ! command -v $(WIN_CXX) >/dev/null 2>&1 || [ ! -d $(WIN_SDL) ]; then \
		echo 'Faltam MinGW ou SDL2 para Windows. Rode: make deps-win && make win'; \
		exit 1; \
	fi
	$(WIN_CXX) $(CXXFLAGS) $(INCLUDES) -I$(WIN_SDL)/include/SDL2 $(SRC) -L$(WIN_SDL)/lib \
		-lmingw32 -lSDL2main -lSDL2 -lopengl32 -static-libgcc -static-libstdc++ -mconsole -o $(WIN_EXE)
	$(WIN_CXX) $(CXXFLAGS) $(INCLUDES) -I$(WIN_SDL)/include/SDL2 $(EDITOR_SRC) -L$(WIN_SDL)/lib \
		-lmingw32 -lSDL2main -lSDL2 -lopengl32 -static-libgcc -static-libstdc++ -mconsole -o $(EDITOR).exe
	cp $(WIN_SDL)/bin/SDL2.dll .
	@echo "✅ ${WIN_EXE} e $(EDITOR).exe compilados (copie os dois .exe, SDL2.dll, data/, maps/, shaders/, images/ e sounds/ para o Windows)."

$(NAME): $(SRC)
	@if ! pkg-config --exists sdl2 >/dev/null 2>&1; then \
		echo 'SDL2 não está instalado. Rode: make deps && make'; \
		exit 1; \
	fi
	@if ! pkg-config --exists gl >/dev/null 2>&1; then \
		echo 'OpenGL não está instalado. Rode: make deps && make'; \
		exit 1; \
	fi
	$(COMPILER) $(CXXFLAGS) $(INCLUDES) $$(pkg-config --cflags sdl2) $(SRC) $$(pkg-config --libs sdl2) $$(pkg-config --libs gl) -ldl -o $(NAME)
	@clear >/dev/null 2>&1 || true
	@echo "✅ ${NAME} is compiled."

$(EDITOR): $(EDITOR_SRC)
	@if ! pkg-config --exists sdl2 >/dev/null 2>&1; then \
		echo 'SDL2 não está instalado. Rode: make deps && make'; \
		exit 1; \
	fi
	$(COMPILER) $(CXXFLAGS) $(INCLUDES) $$(pkg-config --cflags sdl2) $(EDITOR_SRC) $$(pkg-config --libs sdl2) $$(pkg-config --libs gl) -ldl -o $(EDITOR)
	@echo "✅ $(EDITOR) is compiled."

# Validador de mapas em linha de comando (não precisa de SDL/OpenGL).
MAPCHECK = mapcheck

$(MAPCHECK): tools/mapcheck.cpp $(MAP_SRC)
	$(COMPILER) $(CXXFLAGS) -Wall -Wextra -Iinclude tools/mapcheck.cpp $(MAP_SRC) -o $(MAPCHECK)

# Testes da balística do tiro (semente, comando, recuo, histórico), também sem SDL/OpenGL.
BALLISTICS_TEST = tests/ballistics_test

$(BALLISTICS_TEST): tests/ballistics_test.cpp $(SRC_DIR)/game/ballistics.cpp include/game/ballistics.hpp
	$(COMPILER) $(CXXFLAGS) -Wall -Wextra -Iinclude -Ithird_party/glm tests/ballistics_test.cpp $(SRC_DIR)/game/ballistics.cpp -o $(BALLISTICS_TEST)

# Testes do documento do editor (pintar, objetos, desfazer, gravar) e da importação de texturas, sem SDL/OpenGL.
EDITOR_TEST = tests/editor_test
EDITOR_TEST_SRC = $(SRC_DIR)/editor/editor_document.cpp $(SRC_DIR)/editor/editor_files.cpp

$(EDITOR_TEST): tests/editor_test.cpp $(EDITOR_TEST_SRC) include/editor/editor_document.hpp include/editor/editor_files.hpp $(MAP_SRC)
	$(COMPILER) $(CXXFLAGS) -Wall -Wextra -Iinclude tests/editor_test.cpp $(EDITOR_TEST_SRC) $(MAP_SRC) -o $(EDITOR_TEST)

# Testes da escolha de direção dos sprites (8 vistas), sem SDL/OpenGL.
SPRITE_TEST = tests/sprite_test

$(SPRITE_TEST): tests/sprite_test.cpp include/game/sprite_direction.hpp
	$(COMPILER) $(CXXFLAGS) -Wall -Wextra -Iinclude tests/sprite_test.cpp -o $(SPRITE_TEST)

test: $(MAPCHECK) $(BALLISTICS_TEST) $(EDITOR_TEST) $(SPRITE_TEST)
	./$(BALLISTICS_TEST)
	./$(EDITOR_TEST)
	./$(SPRITE_TEST)
	bash scripts/test-maps.sh

clean:
	rm -rf $(NAME) $(WIN_EXE) $(EDITOR) $(EDITOR).exe SDL2.dll $(MAPCHECK) $(BALLISTICS_TEST) $(EDITOR_TEST) $(SPRITE_TEST)
	@clear >/dev/null 2>&1 || true
	@echo "🗑️ executable removed."

re: clean all
