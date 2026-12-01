#ifndef EDITOR_APP_HPP
# define EDITOR_APP_HPP

# include "editor/editor_document.hpp"
# include "editor/editor_input.hpp"
# include "editor/editor_ui.hpp"
# include "map/catalog.hpp"
# include "map/map_messages.hpp"
# include "map/map_validator.hpp"
# include "platform/window.hpp"
# include "render/shader.hpp"
# include "render/texture.hpp"

# include <map>
# include <memory>
# include <set>
# include <string>
# include <vector>

// Editor de mapas (wolf-editor): grade 2D, paleta de paredes e objetos, propriedades do mapa,
// validação ao vivo, abrir/salvar em maps/ (sempre formato v1), desfazer e "Testar" no jogo.
class EditorApp
{
	public:
		explicit EditorApp(const std::string& mapPath);
		void run();

	private:
		enum Tool { ToolBrush, ToolRect, ToolFill, ToolPicker };
		enum Dialog { DialogNone, DialogOpen, DialogSaveAs, DialogDiscard, DialogOverwrite, DialogImport };
		enum Focus { FocusNone, FocusName, FocusSaveName };

		// Item da paleta: célula da grade ou objeto da lista.
		struct PaletteEntry
		{
			std::string label;
			bool isCell;
			char cell;
			MapObject object;
			int textureId;	// miniatura (0 = sem textura: usa a cor e o símbolo)
			int frames;		// quadros da folha da miniatura (0 = quadrados, contados pela textura)
			int rows;		// linhas (direções) da folha da miniatura
		};

		struct Layout
		{
			UiRect top, left, right, view, messages, status;
		};

		Window window;
		Shader shader;
		TextureCatalog textures;
		EditorInput input;
		EditorUi ui;
		EditorDocument doc;

		std::map<char, ItemDef> items;
		std::map<char, EnemyDef> enemies;
		std::map<int, WeaponDef> weapons;
		std::set<int> textureIds;
		std::vector<int> textureList;
		std::map<int, std::string> texturePaths;	// catálogo de texturas (id -> arquivo)
		// Diálogo IMPORTAR: imagens de images/ fora do catálogo e as miniaturas já carregadas.
		std::vector<std::string> importFiles;
		std::map<std::string, std::unique_ptr<Texture> > previews;
		MapCatalogs catalogs;
		std::string mapsFolder;

		std::vector<PaletteEntry> palette;
		int selected;
		Tool tool;
		int newDir;		// -1 = sem dir; senão 0, 90, 180, 270

		// Vista da grade
		float zoom;		// pixels por célula
		float panX;		// canto da grade em relação ao canto da vista
		float panY;
		bool viewFitted;
		bool panning;
		int lastMouseX;
		int lastMouseY;

		// Traço do mouse na grade
		bool stroking;
		bool erasing;
		int lastCol;
		int lastRow;
		bool rectActive;
		int rectCol;
		int rectRow;

		// Validação (sobre o texto v1 que seria gravado, para as linhas baterem com o arquivo)
		std::vector<MapMessage> messages;
		MapData validated;
		int errorCount;
		int warningCount;
		int highlightCol;
		int highlightRow;
		int highlightWholeRow;	// -1 = nenhuma linha da grade destacada

		Dialog dialog;
		std::string pending;	// ação depois de "descartar alterações?": "new", "quit" ou "open:<arquivo>"
		Focus focus;
		std::string fieldText;
		std::vector<std::string> mapFiles;
		std::vector<std::string> dialogMessages;
		int leftScroll;
		int listScroll;
		int messageScroll;
		std::string status;
		UiColor statusColor;
		bool running;

		void loadCatalogs();
		void buildPalette();
		void openFile(const std::string& path);
		bool saveTo(const std::string& path);
		void save();
		void testInGame();
		// Importar texturas: abrir o diálogo, registrar uma imagem de images/ e copiar um arquivo solto na janela.
		void openImport();
		bool registerTexture(const std::string& imagePath);
		void importDropped(const std::string& path);
		void requestAction(const std::string& action);
		void doAction(const std::string& action);
		void setStatus(const std::string& text, UiColor color);
		void validate();
		void fitView(const UiRect& view);

		Layout layout() const;
		bool cellAtMouse(const UiRect& view, int& col, int& row) const;
		void applyAt(int col, int row);
		void handleKeys();
		void handleGrid(const UiRect& view);
		void commitName();

		void drawTopBar(const UiRect& area);
		void drawLeft(const UiRect& area);
		void drawRight(const UiRect& area);
		void drawGrid(const UiRect& view);
		void drawMessages(const UiRect& area);
		void drawStatus(const UiRect& area, const UiRect& view);
		void drawDialog();
		void drawCellContent(const UiRect& cell, char structure, const MapObject* object);
		// Seletor "< valor >" com miniatura opcional; devolve -1, 0 ou +1.
		int selector(const UiRect& area, const std::string& label, const std::string& value, int textureId);
		int textureStep(int current, int step, bool allowDefault) const;
};

#endif
