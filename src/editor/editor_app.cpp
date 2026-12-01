#include "editor/editor_app.hpp"
#include "editor/editor_files.hpp"
#include "map/map_files.hpp"
#include "map/map_parser.hpp"
#include "map/map_writer.hpp"

#include <glad/glad.h>
#include "stb_image.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace
{
	const char* TEXTURE_CATALOG = "data/textures.txt";
	const char* ITEM_CATALOG = "data/items.txt";
	const char* ENEMY_CATALOG = "data/enemies.txt";
	const char* WEAPON_CATALOG = "data/weapons.txt";
	const char* TEST_FILE = ".editor-teste.txt";
	const char* IMAGES_FOLDER = "images/";

	const int TOP_H = 36;
	const int STATUS_H = 24;
	const int LEFT_W = 236;
	const int RIGHT_W = 290;
	const int MESSAGES_H = 132;
	const int ROW = 26;		// altura de uma linha de painel
	const int TILE = 40;	// lado de um ladrilho de parede na paleta

	UiRect rect(int x, int y, int w, int h)
	{
		UiRect r = {x, y, w, h};
		return r;
	}

	std::string toText(int value)
	{
		std::ostringstream oss;
		oss << value;
		return oss.str();
	}

	std::string dirName(int dir)
	{
		switch (dir)
		{
			case 0: return "0 NORTE";
			case 90: return "90 LESTE";
			case 180: return "180 SUL";
			case 270: return "270 OESTE";
			default: return "SEM DIR";
		}
	}

	// Apaga o último caractere UTF-8 inteiro.
	void popChar(std::string& text)
	{
		while (!text.empty() && (static_cast<unsigned char>(text[text.size() - 1]) & 0xC0) == 0x80)
			text.erase(text.size() - 1);
		if (!text.empty())
			text.erase(text.size() - 1);
	}

	std::string trimmed(const std::string& text)
	{
		std::size_t a = text.find_first_not_of(" \t");
		if (a == std::string::npos)
			return "";
		std::size_t b = text.find_last_not_of(" \t");
		return text.substr(a, b - a + 1);
	}
}

EditorApp::EditorApp(const std::string& mapPath)
	: window(Resolution(1280, 720), DisplayWindowed, "wolfTrue3D - editor"),
	  shader("shaders/vertexShader.glsl", "shaders/fragmentShader.glsl"),
	  ui(shader, textures),
	  mapsFolder("maps/"),
	  selected(1), tool(ToolBrush), newDir(-1),
	  zoom(32.0f), panX(0.0f), panY(0.0f), viewFitted(false), panning(false), lastMouseX(0), lastMouseY(0),
	  stroking(false), erasing(false), lastCol(-1), lastRow(-1), rectActive(false), rectCol(0), rectRow(0),
	  errorCount(0), warningCount(0), highlightCol(-1), highlightRow(-1), highlightWholeRow(-1),
	  dialog(DialogNone), focus(FocusNone), leftScroll(0), listScroll(0), messageScroll(0),
	  statusColor(UiColors::TEXT_DIM), running(true)
{
	if (!this->textures.load(TEXTURE_CATALOG))
		throw std::runtime_error("Não foi possível carregar o catálogo de texturas");
	this->loadCatalogs();
	this->buildPalette();
	if (!mapPath.empty())
	{
		if (MapFiles::exists(mapPath))
			this->openFile(mapPath);
		else
		{
			this->doc.newMap(16, 12);
			this->doc.setPath(mapPath);
			this->setStatus("MAPA NOVO: SALVAR GRAVA EM " + mapPath, UiColors::TEXT_DIM);
		}
	}
	this->validate();
}

void EditorApp::loadCatalogs()
{
	std::map<int, std::string> catalog;
	std::vector<MapMessage> messages;
	bool ok = readTextureCatalog(TEXTURE_CATALOG, catalog, messages);
	ok = readItemCatalog(ITEM_CATALOG, this->items, messages) && ok;
	ok = readEnemyCatalog(ENEMY_CATALOG, this->enemies, messages) && ok;
	ok = readWeaponCatalog(WEAPON_CATALOG, this->weapons, messages) && ok;
	ok = checkCatalogSymbols(this->items, this->enemies, messages) && ok;
	printMapMessages(std::cerr, "data/", messages);
	if (!ok)
		throw std::runtime_error("Catálogo com erro em data/");
	this->texturePaths = catalog;
	this->textureIds = catalogIds(catalog);
	this->textureList.assign(this->textureIds.begin(), this->textureIds.end());
	this->catalogs.textureIds = &this->textureIds;
	this->catalogs.items = &this->items;
	this->catalogs.enemies = &this->enemies;
	this->catalogs.weapons = &this->weapons;
}

void EditorApp::buildPalette()
{
	this->palette.clear();
	const char cells[11] = {'.', '#', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
	for (int i = 0; i < 11; ++i)
	{
		PaletteEntry entry;
		entry.label = cells[i] == '.' ? "VAZIO" : std::string(1, cells[i]);
		entry.isCell = true;
		entry.cell = cells[i];
		entry.textureId = 0;
		entry.frames = 1;
		entry.rows = 1;
		this->palette.push_back(entry);
	}
	struct Fixed { const char* label; MapObject::Kind kind; bool locked; };
	const Fixed fixed[4] = {
		{"SPAWN", MapObject::Spawn, false}, {"PORTA", MapObject::Door, false},
		{"PORTA TRANCADA", MapObject::Door, true}, {"SAIDA", MapObject::Exit, false}};
	for (int i = 0; i < 4; ++i)
	{
		PaletteEntry entry;
		entry.label = fixed[i].label;
		entry.isCell = false;
		entry.cell = '\0';
		entry.object = MapObject(fixed[i].kind, 0, 0, 0);
		entry.object.locked = fixed[i].locked;
		entry.textureId = 0;
		entry.frames = 1;
		entry.rows = 1;
		this->palette.push_back(entry);
	}
	for (std::map<char, EnemyDef>::const_iterator it = this->enemies.begin(); it != this->enemies.end(); ++it)
	{
		PaletteEntry entry;
		entry.label = it->second.name;
		entry.isCell = false;
		entry.cell = '\0';
		entry.object = MapObject(MapObject::Enemy, 0, 0, 0);
		entry.object.name = it->second.name;
		entry.textureId = it->second.textureId;
		entry.frames = 0;	// inimigo: quadro "parado, de frente" de uma folha de quadros quadrados
		entry.rows = it->second.directions;
		this->palette.push_back(entry);
	}
	for (std::map<char, ItemDef>::const_iterator it = this->items.begin(); it != this->items.end(); ++it)
	{
		PaletteEntry entry;
		entry.label = it->second.name;
		entry.isCell = false;
		entry.cell = '\0';
		entry.object = MapObject(MapObject::Item, 0, 0, 0);
		entry.object.name = it->second.name;
		entry.textureId = it->second.textureId;
		entry.frames = 1;
		entry.rows = 1;
		this->palette.push_back(entry);
	}
}

void EditorApp::setStatus(const std::string& text, UiColor color)
{
	this->status = text;
	this->statusColor = color;
}

void EditorApp::openFile(const std::string& path)
{
	MapData map;
	std::vector<MapMessage> messages;
	bool ok = loadMapFile(path, map, messages);
	if (ok)
		resolveMapObjects(map, this->catalogs, messages);
	if (!ok || hasMapErrors(messages))
	{
		this->dialogMessages.clear();
		for (std::size_t i = 0; i < messages.size() && this->dialogMessages.size() < 6; ++i)
			if (messages[i].level == MapMessage::Error)
				this->dialogMessages.push_back("LINHA " + toText(messages[i].line) + ": " + messages[i].text);
		this->setStatus("NAO FOI POSSIVEL ABRIR " + path, UiColors::ERROR);
		this->dialog = DialogOpen;
		return;
	}
	int version = map.version;
	this->doc.load(map, path);
	this->viewFitted = false;
	this->highlightCol = -1;
	this->highlightWholeRow = -1;
	this->dialog = DialogNone;
	this->setStatus(version == 0 ? "ABERTO (FORMATO ANTIGO V0: SERA SALVO EM V1)" : "ABERTO " + path,
		version == 0 ? UiColors::WARNING : UiColors::TEXT_DIM);
}

bool EditorApp::saveTo(const std::string& path)
{
	std::ostringstream text;
	std::vector<MapMessage> messages;
	if (!writeMap(this->doc.map(), text, messages))
	{
		this->setStatus("NAO FOI POSSIVEL GRAVAR O MAPA", UiColors::ERROR);
		return false;
	}
	std::ofstream file(path.c_str(), std::ios::binary);
	file << text.str();
	if (!file)
	{
		this->setStatus("NAO FOI POSSIVEL GRAVAR " + path, UiColors::ERROR);
		return false;
	}
	return true;
}

void EditorApp::save()
{
	if (this->doc.path().empty())
	{
		this->dialog = DialogSaveAs;
		this->focus = FocusSaveName;
		this->fieldText.clear();
		return;
	}
	if (!this->saveTo(this->doc.path()))
		return;
	this->doc.markSaved();
	if (this->errorCount > 0)
		this->setStatus("SALVO COM ERROS: O JOGO NAO ABRE ESTE MAPA AINDA", UiColors::WARNING);
	else
		this->setStatus("SALVO EM " + this->doc.path(), UiColors::OK);
}

void EditorApp::testInGame()
{
	if (this->errorCount > 0)
	{
		this->setStatus("CORRIJA OS ERROS ANTES DE TESTAR", UiColors::ERROR);
		return;
	}
	std::string folder = this->doc.path().empty() ? this->mapsFolder : MapFiles::folderOf(this->doc.path());
	std::string path = folder + TEST_FILE;
	if (path.find('\'') != std::string::npos || path.find('"') != std::string::npos)
	{
		this->setStatus("CAMINHO DO MAPA COM ASPAS: NAO DA PARA TESTAR", UiColors::ERROR);
		return;
	}
	if (!this->saveTo(path))
		return;
	// O jogo fica ao lado do editor (mesma pasta dos executáveis), não importa de onde o editor foi aberto.
	std::string baseDir;
	if (char* base = SDL_GetBasePath())
	{
		baseDir = base;
		SDL_free(base);
	}
	std::string game = EditorFiles::findGame(baseDir);
	if (game.empty())
	{
#ifdef _WIN32
		this->setStatus("NAO ACHEI WOLF.EXE NA PASTA DO EDITOR (COPIE OS DOIS .EXE JUNTOS)", UiColors::ERROR);
#else
		this->setStatus("NAO ACHEI ./WOLF NA PASTA DO EDITOR (COMPILE COM MAKE)", UiColors::ERROR);
#endif
		return;
	}
	std::string error;
	if (EditorFiles::launchGame(game, path, error))
		this->setStatus("JOGO ABERTO COM " + path, UiColors::OK);
	else
		this->setStatus("NAO FOI POSSIVEL ABRIR O JOGO: " + error, UiColors::ERROR);
}

void EditorApp::openImport()
{
	// Imagens de images/ que nenhuma linha do catálogo usa ainda.
	std::set<std::string> used;
	for (std::map<int, std::string>::const_iterator it = this->texturePaths.begin(); it != this->texturePaths.end(); ++it)
		used.insert(it->second);
	this->importFiles.clear();
	std::vector<std::string> files = EditorFiles::listImages(IMAGES_FOLDER);
	for (std::size_t i = 0; i < files.size(); ++i)
		if (used.find(IMAGES_FOLDER + files[i]) == used.end())
			this->importFiles.push_back(files[i]);
	this->listScroll = 0;
	this->dialogMessages.clear();
	this->dialog = DialogImport;
}

bool EditorApp::registerTexture(const std::string& imagePath)
{
	for (std::map<int, std::string>::const_iterator it = this->texturePaths.begin(); it != this->texturePaths.end(); ++it)
		if (it->second == imagePath)
		{
			this->setStatus("ESSA IMAGEM JA E A TEXTURA " + toText(it->first), UiColors::WARNING);
			return false;
		}
	int id = EditorFiles::nextTextureId(this->textureIds);
	// Carrega antes de gravar: imagem que não abre não entra no catálogo.
	if (!this->textures.add(id, imagePath))
	{
		this->setStatus("NAO FOI POSSIVEL ABRIR A IMAGEM " + MapFiles::fileOf(imagePath), UiColors::ERROR);
		return false;
	}
	if (!EditorFiles::appendTextureEntry(TEXTURE_CATALOG, id, imagePath))
	{
		this->setStatus(std::string("NAO FOI POSSIVEL GRAVAR ") + TEXTURE_CATALOG, UiColors::ERROR);
		return false;
	}
	this->texturePaths[id] = imagePath;
	this->textureIds.insert(id);
	this->textureList.assign(this->textureIds.begin(), this->textureIds.end());
	this->previews.erase(MapFiles::fileOf(imagePath));

	// Parede escolhida na paleta passa a usar a textura nova (um passo do desfazer).
	std::string applied;
	const PaletteEntry& entry = this->palette[static_cast<std::size_t>(this->selected)];
	if (entry.isCell && (entry.cell == '#' || (entry.cell >= '1' && entry.cell <= '9')))
	{
		this->doc.begin();
		MapData& edit = this->doc.edit();
		if (entry.cell == '#')
		{
			edit.wallTexture = id;
			edit.wallLine = 1;
		}
		else
		{
			edit.symbolTextures[entry.cell - '1'] = id;
			edit.symbolLines[entry.cell - '1'] = 1;
		}
		applied = std::string(" NA PAREDE ") + entry.cell;
	}

	// Avisos: a importação acontece, mas parede fica melhor quadrada e em potência de 2 (docs/05).
	const Texture* texture = this->textures.find(id);
	int w = texture ? texture->width() : 0;
	int h = texture ? texture->height() : 0;
	bool pow2 = w > 0 && (w & (w - 1)) == 0;
	std::string warning;
	if (w != h)
		warning = " (AVISO: " + toText(w) + "X" + toText(h) + " NAO E QUADRADA)";
	else if (!pow2)
		warning = " (AVISO: " + toText(w) + "X" + toText(h) + ", USE 64 OU 128)";
	else if (imagePath.find(' ') != std::string::npos)
		warning = " (AVISO: NOME COM ESPACO)";
	this->setStatus("TEXTURA " + toText(id) + " IMPORTADA" + applied + warning,
		warning.empty() ? UiColors::OK : UiColors::WARNING);
	return true;
}

void EditorApp::importDropped(const std::string& path)
{
	std::string file = MapFiles::fileOf(path);
	int w = 0;
	int h = 0;
	int channels = 0;
	if (!EditorFiles::isImageName(file) || !stbi_info(path.c_str(), &w, &h, &channels))
	{
		this->setStatus("SO DA PARA IMPORTAR IMAGENS PNG, JPG, BMP OU TGA: " + file, UiColors::ERROR);
		return;
	}
	std::string copy = EditorFiles::importCopy(path, IMAGES_FOLDER);
	if (copy.empty())
	{
		this->setStatus(std::string("NAO FOI POSSIVEL COPIAR PARA ") + IMAGES_FOLDER, UiColors::ERROR);
		return;
	}
	if (this->registerTexture(copy) && this->dialog == DialogImport)
		this->openImport();
}

void EditorApp::requestAction(const std::string& action)
{
	if (this->doc.modified())
	{
		this->pending = action;
		this->dialog = DialogDiscard;
		return;
	}
	this->doAction(action);
}

void EditorApp::doAction(const std::string& action)
{
	this->dialog = DialogNone;
	if (action == "quit")
		this->running = false;
	else if (action == "new")
	{
		this->doc.newMap(16, 12);
		this->viewFitted = false;
		this->setStatus("MAPA NOVO", UiColors::TEXT_DIM);
	}
	else if (action.compare(0, 5, "open:") == 0)
		this->openFile(action.substr(5));
}

void EditorApp::validate()
{
	// Valida o texto que seria gravado: as linhas das mensagens batem com o arquivo e com os objetos.
	std::ostringstream text;
	std::vector<MapMessage> ignored;
	writeMap(this->doc.map(), text, ignored);
	std::istringstream in(text.str());
	this->messages.clear();
	this->validated = MapData();
	parseMap(in, this->validated, this->messages);
	std::string folder = this->doc.path().empty() ? this->mapsFolder : MapFiles::folderOf(this->doc.path());
	if (!this->validated.nextMap.empty())
		this->validated.nextMapPath = folder + this->validated.nextMap;
	if (!hasMapErrors(this->messages))
		validateMap(this->validated, this->catalogs, this->messages);
	this->errorCount = 0;
	this->warningCount = 0;
	for (std::size_t i = 0; i < this->messages.size(); ++i)
	{
		if (this->messages[i].level == MapMessage::Error)
			++this->errorCount;
		else
			++this->warningCount;
	}
}

EditorApp::Layout EditorApp::layout() const
{
	int w = this->window.width();
	int h = this->window.height();
	Layout l;
	l.top = rect(0, 0, w, TOP_H);
	l.status = rect(0, h - STATUS_H, w, STATUS_H);
	l.left = rect(0, TOP_H, LEFT_W, h - TOP_H - STATUS_H);
	l.right = rect(w - RIGHT_W, TOP_H, RIGHT_W, h - TOP_H - STATUS_H);
	l.messages = rect(LEFT_W, h - STATUS_H - MESSAGES_H, w - LEFT_W - RIGHT_W, MESSAGES_H);
	l.view = rect(LEFT_W, TOP_H, w - LEFT_W - RIGHT_W, h - TOP_H - STATUS_H - MESSAGES_H);
	return l;
}

void EditorApp::fitView(const UiRect& view)
{
	float cols = static_cast<float>(std::max(1, this->doc.width()));
	float rows = static_cast<float>(std::max(1, this->doc.height()));
	this->zoom = std::floor(std::min((view.w - 20) / cols, (view.h - 20) / rows));
	this->zoom = std::max(6.0f, std::min(64.0f, this->zoom));
	this->panX = (view.w - cols * this->zoom) * 0.5f;
	this->panY = (view.h - rows * this->zoom) * 0.5f;
	this->viewFitted = true;
}

bool EditorApp::cellAtMouse(const UiRect& view, int& col, int& row) const
{
	float x = static_cast<float>(this->input.mouseX - view.x) - this->panX;
	float y = static_cast<float>(this->input.mouseY - view.y) - this->panY;
	col = static_cast<int>(std::floor(x / this->zoom));
	row = static_cast<int>(std::floor(y / this->zoom));
	return this->doc.inside(col, row);
}

void EditorApp::applyAt(int col, int row)
{
	if (!this->doc.inside(col, row))
		return;
	if (this->erasing)
	{
		this->doc.removeAt(col, row);
		return;
	}
	const PaletteEntry& entry = this->palette[static_cast<std::size_t>(this->selected)];
	if (entry.isCell)
		this->doc.setCell(col, row, entry.cell);
	else
	{
		MapObject object = entry.object;
		object.col = col;
		object.row = row;
		if ((object.kind == MapObject::Spawn || object.kind == MapObject::Enemy) && this->newDir >= 0)
		{
			object.hasDir = true;
			object.dir = static_cast<float>(this->newDir);
		}
		this->doc.placeObject(object);
	}
}

void EditorApp::commitName()
{
	if (this->focus != FocusName)
		return;
	std::string name = trimmed(this->fieldText);
	if (name != this->doc.map().name)
	{
		this->doc.begin();
		this->doc.edit().name = name;
	}
	this->focus = FocusNone;
}

void EditorApp::handleKeys()
{
	SDL_Keycode key = this->input.key;
	// Campo de texto com foco: as teclas viram texto.
	if (this->focus != FocusNone)
	{
		this->fieldText += this->input.text;
		if (key == SDLK_BACKSPACE)
			popChar(this->fieldText);
		else if (key == SDLK_ESCAPE)
		{
			this->focus = FocusNone;
			if (this->dialog == DialogSaveAs)
				this->dialog = DialogNone;
		}
		else if (key == SDLK_RETURN || key == SDLK_KP_ENTER)
		{
			if (this->focus == FocusName)
				this->commitName();
			else if (this->dialog == DialogSaveAs)
			{
				std::string name = trimmed(this->fieldText);
				if (name.size() > 4 && name.substr(name.size() - 4) == ".txt")
					name = name.substr(0, name.size() - 4);
				if (!EditorFiles::validName(name))
					this->setStatus("NOME INVALIDO: USE LETRAS, NUMEROS, - E _", UiColors::ERROR);
				else
				{
					std::string path = this->mapsFolder + name + ".txt";
					this->pending = path;
					if (MapFiles::exists(path) && path != this->doc.path())
						this->dialog = DialogOverwrite;
					else
					{
						this->doc.setPath(path);
						this->focus = FocusNone;
						this->dialog = DialogNone;
						this->save();
					}
				}
			}
		}
		return;
	}

	if (key == SDLK_ESCAPE)
	{
		if (this->dialog != DialogNone)
			this->dialog = DialogNone;
		else
			this->requestAction("quit");
		return;
	}
	if (this->dialog != DialogNone)
		return;
	if (this->input.ctrl)
	{
		if (key == SDLK_z)
			this->doc.undo();
		else if (key == SDLK_y)
			this->doc.redo();
		else if (key == SDLK_n)
			this->requestAction("new");
		else if (key == SDLK_o)
		{
			this->mapFiles = MapFiles::listMaps(this->mapsFolder);
			this->dialogMessages.clear();
			this->dialog = DialogOpen;
		}
		else if (key == SDLK_s && this->input.shift)
		{
			this->dialog = DialogSaveAs;
			this->focus = FocusSaveName;
			this->fieldText.clear();
		}
		else if (key == SDLK_s)
			this->save();
		else if (key == SDLK_i)
			this->openImport();
		return;
	}
	if (key == SDLK_F5)
		this->testInGame();
	else if (key == SDLK_b)
		this->tool = ToolBrush;
	else if (key == SDLK_g)
		this->tool = ToolRect;
	else if (key == SDLK_f)
		this->tool = ToolFill;
	else if (key == SDLK_i)
		this->tool = ToolPicker;
	else if (key == SDLK_r)
	{
		Layout l = this->layout();
		int col = 0;
		int row = 0;
		if (this->cellAtMouse(l.view, col, row))
		{
			this->doc.begin();
			this->doc.rotateAt(col, row);
		}
	}
}

void EditorApp::handleGrid(const UiRect& view)
{
	bool over = this->ui.inputEnabled() && view.contains(this->input.mouseX, this->input.mouseY);
	int col = 0;
	int row = 0;
	bool inside = this->cellAtMouse(view, col, row);

	// Zoom na roda, mantendo a célula sob o mouse no lugar.
	if (over && this->input.wheel != 0)
	{
		float before = this->zoom;
		float factor = this->input.wheel > 0 ? 1.25f : 0.8f;
		this->zoom = std::max(6.0f, std::min(96.0f, std::floor(this->zoom * factor + 0.5f)));
		float mx = static_cast<float>(this->input.mouseX - view.x);
		float my = static_cast<float>(this->input.mouseY - view.y);
		this->panX = mx - (mx - this->panX) * this->zoom / before;
		this->panY = my - (my - this->panY) * this->zoom / before;
	}

	// Mover a vista: botão do meio, ou espaço + botão esquerdo.
	bool panButton = this->input.middleDown || (this->input.spaceDown && this->input.leftDown);
	if (panButton && (this->panning || over))
	{
		if (this->panning)
		{
			this->panX += static_cast<float>(this->input.mouseX - this->lastMouseX);
			this->panY += static_cast<float>(this->input.mouseY - this->lastMouseY);
		}
		this->panning = true;
		this->lastMouseX = this->input.mouseX;
		this->lastMouseY = this->input.mouseY;
		return;
	}
	this->panning = false;

	// Começo de um traço (esquerdo aplica, direito apaga).
	if (over && (this->input.leftPressed || this->input.rightPressed) && !this->stroking)
	{
		this->erasing = this->input.rightPressed;
		if (!this->erasing && this->tool == ToolPicker)
		{
			if (inside)
			{
				const MapObject* object = this->doc.objectAt(col, row);
				char cell = this->doc.cellAt(col, row);
				for (std::size_t i = 0; i < this->palette.size(); ++i)
				{
					const PaletteEntry& entry = this->palette[i];
					bool match = object
						? (!entry.isCell && entry.object.kind == object->kind && entry.object.name == object->name
							&& entry.object.locked == object->locked)
						: (entry.isCell && (entry.cell == cell || (entry.cell == '.' && cell == ' ')));
					if (match)
					{
						this->selected = static_cast<int>(i);
						break;
					}
				}
				this->tool = ToolBrush;
			}
			return;
		}
		this->doc.begin();
		if (!this->erasing && this->tool == ToolFill)
		{
			const PaletteEntry& entry = this->palette[static_cast<std::size_t>(this->selected)];
			if (!entry.isCell)
				this->setStatus("O BALDE PREENCHE SO PAREDES E VAZIO", UiColors::WARNING);
			else if (inside)
				this->doc.floodFill(col, row, entry.cell);
			return;
		}
		if (!this->erasing && this->tool == ToolRect)
		{
			this->rectActive = inside;
			this->rectCol = col;
			this->rectRow = row;
			this->stroking = inside;
			return;
		}
		this->stroking = true;
		this->lastCol = col;
		this->lastRow = row;
		this->applyAt(col, row);
		return;
	}

	bool held = this->erasing ? this->input.rightDown : this->input.leftDown;
	if (this->stroking && held && !this->rectActive)
	{
		// Liga a célula anterior à atual (mouse rápido não deixa buracos).
		int c0 = this->lastCol;
		int r0 = this->lastRow;
		int steps = std::max(std::abs(col - c0), std::abs(row - r0));
		for (int i = 1; i <= steps; ++i)
		{
			int c = c0 + (col - c0) * i / steps;
			int r = r0 + (row - r0) * i / steps;
			this->applyAt(c, r);
		}
		this->lastCol = col;
		this->lastRow = row;
	}
	if (this->stroking && !held)
	{
		if (this->rectActive)
		{
			int c = std::max(0, std::min(this->doc.width() - 1, col));
			int r = std::max(0, std::min(this->doc.height() - 1, row));
			const PaletteEntry& entry = this->palette[static_cast<std::size_t>(this->selected)];
			if (entry.isCell)
				this->doc.fillRect(this->rectCol, this->rectRow, c, r, entry.cell);
			else
			{
				MapObject object = entry.object;
				if ((object.kind == MapObject::Spawn || object.kind == MapObject::Enemy) && this->newDir >= 0)
				{
					object.hasDir = true;
					object.dir = static_cast<float>(this->newDir);
				}
				this->doc.fillRectObject(this->rectCol, this->rectRow, c, r, object);
			}
		}
		this->stroking = false;
		this->rectActive = false;
	}
}

int EditorApp::textureStep(int current, int step, bool allowDefault) const
{
	// Ordem: [padrão (0)], ids do catálogo.
	std::vector<int> values;
	if (allowDefault)
		values.push_back(0);
	values.insert(values.end(), this->textureList.begin(), this->textureList.end());
	if (values.empty())
		return current;
	int index = 0;
	for (std::size_t i = 0; i < values.size(); ++i)
		if (values[i] == current)
			index = static_cast<int>(i);
	int count = static_cast<int>(values.size());
	index = (index + step + count) % count;
	return values[static_cast<std::size_t>(index)];
}

int EditorApp::selector(const UiRect& area, const std::string& label, const std::string& value, int textureId)
{
	int labelW = 104;
	this->ui.text(label, area.x, area.y + 6, UiColors::TEXT_DIM, labelW - 6);
	UiRect leftArrow = rect(area.x + labelW, area.y, 22, area.h);
	UiRect rightArrow = rect(area.x + area.w - 22, area.y, 22, area.h);
	int step = 0;
	if (this->ui.button(leftArrow, "<"))
		step = -1;
	if (this->ui.button(rightArrow, ">"))
		step = 1;
	int x = leftArrow.x + leftArrow.w + 4;
	int w = rightArrow.x - 4 - x;
	if (textureId > 0)
	{
		this->ui.texture(textureId, 0, 1, rect(x, area.y + 1, area.h - 2, area.h - 2));
		x += area.h + 2;
		w -= area.h + 2;
	}
	this->ui.text(value, x, area.y + 6, UiColors::TEXT, w);
	return step;
}

void EditorApp::drawTopBar(const UiRect& area)
{
	this->ui.fill(area, UiColors::PANEL_DARK);
	struct Item { const char* label; int id; };
	const Item items[8] = {{"NOVO", 0}, {"ABRIR", 1}, {"SALVAR", 2}, {"SALVAR COMO", 3},
		{"DESFAZER", 4}, {"REFAZER", 5}, {"TESTAR", 6}, {"IMPORTAR", 7}};
	int x = 6;
	for (int i = 0; i < 8; ++i)
	{
		int w = this->ui.textWidth(items[i].label) + 20;
		bool enabled = true;
		if (items[i].id == 4)
			enabled = this->doc.canUndo();
		if (items[i].id == 5)
			enabled = this->doc.canRedo();
		if (this->ui.button(rect(x, 5, w, TOP_H - 10), items[i].label, false, enabled))
		{
			switch (items[i].id)
			{
				case 0: this->requestAction("new"); break;
				case 1:
					this->mapFiles = MapFiles::listMaps(this->mapsFolder);
					this->dialogMessages.clear();
					this->listScroll = 0;
					this->dialog = DialogOpen;
					break;
				case 2: this->save(); break;
				case 3:
					this->dialog = DialogSaveAs;
					this->focus = FocusSaveName;
					this->fieldText.clear();
					break;
				case 4: this->doc.undo(); break;
				case 5: this->doc.redo(); break;
				case 6: this->testInGame(); break;
				case 7: this->openImport(); break;
			}
		}
		x += w + 6;
	}
	std::string file = this->doc.path().empty() ? "SEM NOME" : MapFiles::fileOf(this->doc.path());
	if (this->doc.modified())
		file += " *";
	this->ui.text(file, x + 10, 11, UiColors::TEXT, area.w - x - 16);
}

void EditorApp::drawLeft(const UiRect& area)
{
	this->ui.fill(area, UiColors::PANEL);
	if (this->ui.hover(area) && this->input.wheel != 0)
		this->leftScroll = std::max(0, this->leftScroll - this->input.wheel * 40);
	this->ui.clip(area);
	int x = area.x + 8;
	int w = area.w - 16;
	int y = area.y + 8 - this->leftScroll;

	this->ui.text("FERRAMENTAS", x, y, UiColors::TEXT_DIM);
	y += 20;
	const char* tools[4] = {"PINCEL (B)", "RETANGULO (G)", "BALDE (F)", "CONTA-GOTAS (I)"};
	for (int i = 0; i < 4; ++i)
	{
		if (this->ui.button(rect(x, y, w, ROW - 4), tools[i], this->tool == i))
			this->tool = static_cast<Tool>(i);
		y += ROW;
	}

	y += 8;
	this->ui.text("PAREDES", x, y, UiColors::TEXT_DIM);
	y += 20;
	const MapData& map = this->doc.map();
	for (int i = 0; i < 11; ++i)
	{
		int tx = x + (i % 5) * (TILE + 4);
		int ty = y + (i / 5) * (TILE + 4);
		UiRect tile = rect(tx, ty, TILE, TILE);
		const PaletteEntry& entry = this->palette[static_cast<std::size_t>(i)];
		if (this->selected == i)
			this->ui.fill(tile, UiColors::ACTIVE);
		UiRect inner = tile.inset(3);
		if (entry.cell == '.')
			this->ui.fill(inner, UiColors::EMPTY);
		else
			this->ui.texture(mapWallTextureFor(map, entry.cell), 0, 1, inner);
		this->ui.fill(rect(inner.x, inner.y, 14, 16), UiColors::PANEL_DARK);
		this->ui.text(entry.cell == '.' ? "." : entry.label, inner.x + 2, inner.y + 1, UiColors::TEXT);
		if (this->ui.clicked(tile))
			this->selected = i;
	}
	y += 3 * (TILE + 4) + 8;

	this->ui.text("OBJETOS", x, y, UiColors::TEXT_DIM);
	y += 20;
	for (std::size_t i = 11; i < this->palette.size(); ++i)
	{
		const PaletteEntry& entry = this->palette[i];
		UiRect line = rect(x, y, w, ROW - 2);
		bool active = this->selected == static_cast<int>(i);
		this->ui.fill(line, active ? UiColors::ACTIVE : (this->ui.hover(line) ? UiColors::BUTTON_HOVER : UiColors::BUTTON));
		this->drawCellContent(rect(x + 1, y + 1, ROW - 4, ROW - 4), '.', &entry.object);
		this->ui.text(entry.label, x + ROW + 2, y + 5, active ? UiColors::PANEL_DARK : UiColors::TEXT, w - ROW - 6);
		if (this->ui.clicked(line))
			this->selected = static_cast<int>(i);
		y += ROW;
	}
	// Limite da rolagem: o fim da lista encosta no fim do painel.
	int content = y + this->leftScroll - area.y + 8;
	this->leftScroll = std::min(this->leftScroll, std::max(0, content - area.h));
	this->ui.noClip();
}

void EditorApp::drawRight(const UiRect& area)
{
	this->ui.fill(area, UiColors::PANEL);
	int x = area.x + 10;
	int w = area.w - 20;
	int y = area.y + 8;
	const MapData& map = this->doc.map();

	this->ui.text("MAPA", x, y, UiColors::TEXT_DIM);
	y += 22;
	// Nome (campo de texto)
	this->ui.text("NOME", x, y + 6, UiColors::TEXT_DIM);
	UiRect field = rect(x + 60, y, w - 60, ROW - 4);
	bool editing = this->focus == FocusName;
	this->ui.fill(field, editing ? UiColors::PANEL_DARK : UiColors::BUTTON);
	this->ui.text((editing ? this->fieldText + "_" : (map.name.empty() ? "(SEM NOME)" : map.name)),
		field.x + 4, field.y + 4, editing ? UiColors::TEXT : (map.name.empty() ? UiColors::TEXT_DIM : UiColors::TEXT), field.w - 8);
	if (this->ui.clicked(field) && !editing)
	{
		this->focus = FocusName;
		this->fieldText = map.name;
	}
	y += ROW + 2;

	// Próximo mapa
	std::vector<std::string> options;
	options.push_back("");
	std::vector<std::string> files = MapFiles::listMaps(this->mapsFolder);
	std::string self = MapFiles::fileOf(this->doc.path());
	for (std::size_t i = 0; i < files.size(); ++i)
		if (files[i] != self)
			options.push_back(files[i]);
	int nextIndex = 0;
	for (std::size_t i = 0; i < options.size(); ++i)
		if (options[i] == map.nextMap)
			nextIndex = static_cast<int>(i);
	if (!map.nextMap.empty() && nextIndex == 0)
	{
		options.push_back(map.nextMap);
		nextIndex = static_cast<int>(options.size()) - 1;
	}
	int step = this->selector(rect(x, y, w, ROW - 4), "PROXIMO", map.nextMap.empty() ? "(FIM DO JOGO)" : map.nextMap, 0);
	if (step != 0)
	{
		int count = static_cast<int>(options.size());
		std::string next = options[static_cast<std::size_t>((nextIndex + step + count) % count)];
		this->doc.begin();
		MapData& edit = this->doc.edit();
		edit.nextMap = next;
		edit.nextMapPath = next;
		edit.nextLine = next.empty() ? 0 : 1;
	}
	y += ROW + 4;

	// Tamanho
	this->ui.text("LARGURA", x, y + 6, UiColors::TEXT_DIM);
	if (this->ui.button(rect(x + 104, y, 26, ROW - 4), "-"))
	{
		this->doc.begin();
		this->doc.resize(this->doc.width() - 1, this->doc.height());
	}
	this->ui.text(toText(this->doc.width()), x + 140, y + 6, UiColors::TEXT);
	if (this->ui.button(rect(x + 184, y, 26, ROW - 4), "+"))
	{
		this->doc.begin();
		this->doc.resize(this->doc.width() + 1, this->doc.height());
	}
	y += ROW;
	this->ui.text("ALTURA", x, y + 6, UiColors::TEXT_DIM);
	if (this->ui.button(rect(x + 104, y, 26, ROW - 4), "-"))
	{
		this->doc.begin();
		this->doc.resize(this->doc.width(), this->doc.height() - 1);
	}
	this->ui.text(toText(this->doc.height()), x + 140, y + 6, UiColors::TEXT);
	if (this->ui.button(rect(x + 184, y, 26, ROW - 4), "+"))
	{
		this->doc.begin();
		this->doc.resize(this->doc.width(), this->doc.height() + 1);
	}
	y += ROW + 8;

	// Texturas
	this->ui.text("TEXTURAS", x, y, UiColors::TEXT_DIM);
	y += 22;
	// Linhas de textura: a parede escolhida na paleta (se for parede) e as fixas do mapa.
	// slot: 0-8 símbolo '1'-'9', 9 '#', 10 chão, 11 teto, 12 porta, 13 trancada, 14 saída.
	std::vector<int> slots;
	const PaletteEntry& entry = this->palette[static_cast<std::size_t>(this->selected)];
	if (entry.isCell && entry.cell == '#')
		slots.push_back(9);
	else if (entry.isCell && entry.cell >= '1' && entry.cell <= '9')
		slots.push_back(entry.cell - '1');
	for (int s = 10; s <= 14; ++s)
		slots.push_back(s);
	for (std::size_t i = 0; i < slots.size(); ++i)
	{
		int slot = slots[i];
		int value = 0;
		int line = 0;
		bool optional = slot <= 8 || slot >= 12;	// símbolo e porta/saída podem ficar no padrão
		std::string label;
		if (slot <= 8) { value = map.symbolTextures[slot]; line = map.symbolLines[slot]; label = std::string("PAREDE ") + static_cast<char>('1' + slot); }
		else if (slot == 9) { value = map.wallTexture; line = map.wallLine; label = "PAREDE #"; }
		else if (slot == 10) { value = map.floorTexture; line = map.floorLine; label = "CHAO"; }
		else if (slot == 11) { value = map.ceilingTexture; line = map.ceilingLine; label = "TETO"; }
		else if (slot == 12) { value = map.doorTexture; line = map.doorLine; label = "PORTA"; }
		else if (slot == 13) { value = map.lockedTexture; line = map.lockedLine; label = "TRANCADA"; }
		else { value = map.exitTexture; line = map.exitLine; label = "SAIDA"; }
		int current = line > 0 || !optional ? value : 0;
		int move = this->selector(rect(x, y, w, ROW - 2), label, current > 0 ? "ID " + toText(current) : "PADRAO", current);
		if (move != 0)
		{
			int next = this->textureStep(current, move, optional);
			int nextLine = next > 0 ? 1 : 0;	// linha > 0 = o gravador escreve a diretiva
			if (next == 0)
				next = optional ? 0 : 1;
			this->doc.begin();
			MapData& edit = this->doc.edit();
			if (slot <= 8) { edit.symbolTextures[slot] = next; edit.symbolLines[slot] = nextLine; }
			else if (slot == 9) { edit.wallTexture = next; edit.wallLine = nextLine; }
			else if (slot == 10) { edit.floorTexture = next; edit.floorLine = nextLine; }
			else if (slot == 11) { edit.ceilingTexture = next; edit.ceilingLine = nextLine; }
			else if (slot == 12) { edit.doorTexture = next; edit.doorLine = nextLine; }
			else if (slot == 13) { edit.lockedTexture = next; edit.lockedLine = nextLine; }
			else { edit.exitTexture = next; edit.exitLine = nextLine; }
		}
		y += ROW;
	}
	y += 8;

	// Direção dos objetos novos
	this->ui.text("OBJETOS NOVOS", x, y, UiColors::TEXT_DIM);
	y += 22;
	int dirStep = this->selector(rect(x, y, w, ROW - 2), "DIRECAO", dirName(this->newDir), 0);
	if (dirStep != 0)
	{
		const int dirs[5] = {-1, 0, 90, 180, 270};
		int index = 0;
		for (int i = 0; i < 5; ++i)
			if (dirs[i] == this->newDir)
				index = i;
		this->newDir = dirs[(index + dirStep + 5) % 5];
	}
	y += ROW + 4;
	const char* hints[6] = {"R: GIRA O OBJETO", "BOTAO DIREITO: APAGA", "RODA: ZOOM", "MEIO/ESPACO: MOVE", "F5: TESTAR NO JOGO",
		"CTRL+I: IMPORTAR"};
	for (int i = 0; i < 6; ++i)
	{
		this->ui.text(hints[i], x, y, UiColors::TEXT_DIM, w);
		y += 18;
	}
}

void EditorApp::drawCellContent(const UiRect& cell, char structure, const MapObject* object)
{
	const MapData& map = this->doc.map();
	if (isMapWallCell(structure))
		this->ui.texture(mapWallTextureFor(map, structure), 0, 1, cell);
	else
		this->ui.fill(cell, UiColors::EMPTY);
	if (!object)
		return;

	int size = std::min(cell.w, cell.h);
	char badge = 0;
	UiColor badgeColor = UiColors::TEXT;
	switch (object->kind)
	{
		case MapObject::Spawn:
			this->ui.fill(cell.inset(size / 6), UiColor{0.20f, 0.55f, 0.95f});
			badge = 'P';
			break;
		case MapObject::Door:
			this->ui.texture(mapWallTextureFor(map, object->locked ? 'L' : 'D'), 0, 1, cell.inset(size / 8));
			badge = object->locked ? 'L' : 'D';
			badgeColor = object->locked ? UiColors::WARNING : UiColors::TEXT;
			break;
		case MapObject::Exit:
			this->ui.texture(mapWallTextureFor(map, 'X'), 0, 1, cell);
			badge = 'X';
			badgeColor = UiColors::OK;
			break;
		case MapObject::Enemy:
		{
			const EnemyDef* enemy = findEnemyByName(this->enemies, object->name);
			if (enemy)
				this->ui.texture(enemy->textureId, 0, 0, cell, 0, enemy->directions);
			else
				this->ui.fill(cell.inset(size / 4), UiColors::ERROR);
			break;
		}
		case MapObject::Item:
		{
			const ItemDef* item = findItemByName(this->items, object->name);
			if (item)
				this->ui.texture(item->textureId, 0, 1, cell.inset(size / 8));
			else
				this->ui.fill(cell.inset(size / 4), UiColors::ERROR);
			break;
		}
		default:
			break;
	}
	if (badge && size >= 16)
	{
		int scale = size >= 30 ? 2 : 1;
		this->ui.fill(rect(cell.x, cell.y, 6 * scale + 2, 7 * scale + 2), UiColors::PANEL_DARK);
		this->ui.text(std::string(1, badge), cell.x + 1, cell.y + 1, badgeColor, 0, scale);
	}
	// Seta de direção (spawn e inimigos com dir): uma barra na borda para onde olha.
	if ((object->kind == MapObject::Spawn || object->kind == MapObject::Enemy) && object->hasDir && size >= 10)
	{
		int t = std::max(2, size / 8);
		int dir = static_cast<int>(object->dir + 0.5f) % 360;
		UiRect bar = rect(cell.x + size / 4, cell.y, size / 2, t);	// norte
		if (dir >= 45 && dir < 135)
			bar = rect(cell.x + cell.w - t, cell.y + size / 4, t, size / 2);
		else if (dir >= 135 && dir < 225)
			bar = rect(cell.x + size / 4, cell.y + cell.h - t, size / 2, t);
		else if (dir >= 225 && dir < 315)
			bar = rect(cell.x, cell.y + size / 4, t, size / 2);
		this->ui.fill(bar, UiColors::ACTIVE);
	}
}

void EditorApp::drawGrid(const UiRect& view)
{
	this->ui.fill(view, UiColors::BACKGROUND);
	this->ui.clip(view);
	int z = static_cast<int>(this->zoom);
	int gap = z >= 12 ? 1 : 0;
	int ox = view.x + static_cast<int>(this->panX);
	int oy = view.y + static_cast<int>(this->panY);
	const MapData& map = this->doc.map();
	int col0 = std::max(0, (view.x - ox) / std::max(1, z));
	int row0 = std::max(0, (view.y - oy) / std::max(1, z));
	for (int row = row0; row < this->doc.height(); ++row)
	{
		int y = oy + row * z;
		if (y > view.y + view.h)
			break;
		const std::string& line = map.rows[static_cast<std::size_t>(row)];
		for (int col = col0; col < static_cast<int>(line.size()); ++col)
		{
			int x = ox + col * z;
			if (x > view.x + view.w)
				break;
			UiRect cell = rect(x, y, z - gap, z - gap);
			this->drawCellContent(cell, line[static_cast<std::size_t>(col)], this->doc.objectAt(col, row));
		}
	}

	// Destaques: mensagem escolhida, retângulo em andamento, célula sob o mouse.
	if (this->highlightWholeRow >= 0)
		this->ui.outline(rect(ox - 2, oy + this->highlightWholeRow * z - 2, this->doc.width() * z + 4, z + 4), UiColors::ERROR, 2);
	if (this->highlightCol >= 0)
		this->ui.outline(rect(ox + this->highlightCol * z - 3, oy + this->highlightRow * z - 3, z + 6, z + 6), UiColors::ERROR, 3);
	int col = 0;
	int row = 0;
	bool inside = this->cellAtMouse(view, col, row);
	if (this->rectActive)
	{
		int c0 = std::min(this->rectCol, col);
		int c1 = std::max(this->rectCol, col);
		int r0 = std::min(this->rectRow, row);
		int r1 = std::max(this->rectRow, row);
		this->ui.outline(rect(ox + c0 * z, oy + r0 * z, (c1 - c0 + 1) * z, (r1 - r0 + 1) * z), UiColors::ACTIVE, 2);
	}
	else if (inside && this->ui.inputEnabled() && view.contains(this->input.mouseX, this->input.mouseY))
		this->ui.outline(rect(ox + col * z, oy + row * z, z, z), UiColors::TEXT, 2);
	this->ui.noClip();
}

void EditorApp::drawMessages(const UiRect& area)
{
	this->ui.fill(area, UiColors::PANEL_DARK);
	int x = area.x + 10;
	std::string summary;
	UiColor color = UiColors::OK;
	if (this->errorCount == 0 && this->warningCount == 0)
		summary = "VALIDACAO: MAPA OK";
	else
	{
		summary = "VALIDACAO: " + toText(this->errorCount) + " ERRO(S), " + toText(this->warningCount) + " AVISO(S)";
		color = this->errorCount > 0 ? UiColors::ERROR : UiColors::WARNING;
	}
	this->ui.text(summary, x, area.y + 6, color, area.w - 20);
	UiRect list = rect(area.x, area.y + 24, area.w, area.h - 26);
	if (this->ui.hover(list) && this->input.wheel != 0)
		this->messageScroll = std::max(0, this->messageScroll - this->input.wheel);
	int visible = list.h / 18;
	int maxScroll = std::max(0, static_cast<int>(this->messages.size()) - visible);
	this->messageScroll = std::min(this->messageScroll, maxScroll);
	this->ui.clip(list);
	for (int i = 0; i < visible; ++i)
	{
		std::size_t index = static_cast<std::size_t>(i + this->messageScroll);
		if (index >= this->messages.size())
			break;
		const MapMessage& message = this->messages[index];
		UiRect line = rect(list.x + 4, list.y + i * 18, list.w - 8, 18);
		if (this->ui.hover(line))
			this->ui.fill(line, UiColors::PANEL);
		bool error = message.level == MapMessage::Error;
		std::string text = std::string(error ? "ERRO: " : "AVISO: ") + message.text;
		this->ui.text(text, line.x + 6, line.y + 2, error ? UiColors::ERROR : UiColors::WARNING, line.w - 12);
		if (this->ui.clicked(line))
		{
			// Acha o objeto (ou a linha da grade) da linha do arquivo citada na mensagem.
			this->highlightCol = -1;
			this->highlightWholeRow = -1;
			for (std::size_t o = 0; o < this->validated.objects.size(); ++o)
			{
				if (this->validated.objects[o].line == message.line)
				{
					this->highlightCol = this->validated.objects[o].col;
					this->highlightRow = this->validated.objects[o].row;
				}
			}
			for (std::size_t r = 0; r < this->validated.rowLines.size() && this->highlightCol < 0; ++r)
				if (this->validated.rowLines[r] == message.line)
					this->highlightWholeRow = static_cast<int>(r);
		}
	}
	this->ui.noClip();
}

void EditorApp::drawStatus(const UiRect& area, const UiRect& view)
{
	this->ui.fill(area, UiColors::PANEL_DARK);
	int col = 0;
	int row = 0;
	std::string cell;
	if (view.contains(this->input.mouseX, this->input.mouseY) && this->cellAtMouse(view, col, row))
		cell = "CELULA " + toText(col) + " " + toText(row);
	this->ui.text(cell, area.x + 10, area.y + 5, UiColors::TEXT);
	this->ui.text(this->status, area.x + 200, area.y + 5, this->statusColor, area.w - 210);
}

void EditorApp::drawDialog()
{
	if (this->dialog == DialogNone)
		return;
	int w = this->ui.width();
	int h = this->ui.height();
	UiRect box = rect(w / 2 - 260, h / 2 - 200, 520, 400);
	if (this->dialog == DialogDiscard || this->dialog == DialogOverwrite)
		box = rect(w / 2 - 240, h / 2 - 70, 480, 140);
	if (this->dialog == DialogSaveAs)
		box = rect(w / 2 - 240, h / 2 - 80, 480, 160);
	if (this->dialog == DialogImport)
		box = rect(w / 2 - 300, h / 2 - 230, 600, 460);
	this->ui.fill(box, UiColors::PANEL);
	this->ui.outline(box, UiColors::BUTTON_HOVER, 2);
	int x = box.x + 16;
	int y = box.y + 14;

	if (this->dialog == DialogOpen)
	{
		this->ui.text("ABRIR MAPA DE MAPS/", x, y, UiColors::TEXT);
		y += 28;
		UiRect list = rect(x, y, box.w - 32, box.h - 110);
		this->ui.fill(list, UiColors::PANEL_DARK);
		if (this->ui.hover(list) && this->input.wheel != 0)
			this->listScroll = std::max(0, this->listScroll - this->input.wheel);
		int visible = list.h / ROW;
		this->listScroll = std::min(this->listScroll, std::max(0, static_cast<int>(this->mapFiles.size()) - visible));
		for (int i = 0; i < visible; ++i)
		{
			std::size_t index = static_cast<std::size_t>(i + this->listScroll);
			if (index >= this->mapFiles.size())
				break;
			UiRect line = rect(list.x + 4, list.y + 4 + i * ROW, list.w - 8, ROW - 4);
			if (this->ui.button(line, this->mapFiles[index]))
				this->requestAction("open:" + this->mapsFolder + this->mapFiles[index]);
		}
		if (this->mapFiles.empty())
			this->ui.text("NENHUM .TXT EM MAPS/", list.x + 8, list.y + 8, UiColors::TEXT_DIM);
		int my = list.y + list.h + 6;
		for (std::size_t i = 0; i < this->dialogMessages.size() && i < 2; ++i)
			this->ui.text(this->dialogMessages[i], x, my + static_cast<int>(i) * 16, UiColors::ERROR, box.w - 32);
		if (this->ui.button(rect(box.x + box.w - 136, box.y + box.h - 34, 120, 26), "CANCELAR"))
			this->dialog = DialogNone;
	}
	else if (this->dialog == DialogImport)
	{
		this->ui.text("IMPORTAR TEXTURA DE IMAGES/", x, y, UiColors::TEXT);
		y += 22;
		this->ui.text("CLIQUE PARA REGISTRAR EM DATA/TEXTURES.TXT", x, y, UiColors::TEXT_DIM, box.w - 32);
		y += 24;
		const int rowH = 52;
		UiRect list = rect(x, y, box.w - 32, rowH * 6 + 8);
		this->ui.fill(list, UiColors::PANEL_DARK);
		if (this->ui.hover(list) && this->input.wheel != 0)
			this->listScroll = std::max(0, this->listScroll - this->input.wheel);
		int visible = (list.h - 8) / rowH;
		this->listScroll = std::min(this->listScroll, std::max(0, static_cast<int>(this->importFiles.size()) - visible));
		std::string chosen;
		for (int i = 0; i < visible; ++i)
		{
			std::size_t index = static_cast<std::size_t>(i + this->listScroll);
			if (index >= this->importFiles.size())
				break;
			const std::string& file = this->importFiles[index];
			UiRect line = rect(list.x + 4, list.y + 4 + i * rowH, list.w - 8, rowH - 4);
			this->ui.fill(line, this->ui.hover(line) ? UiColors::BUTTON_HOVER : UiColors::BUTTON);
			// Miniatura carregada na primeira vez que aparece.
			std::map<std::string, std::unique_ptr<Texture> >::iterator preview = this->previews.find(file);
			if (preview == this->previews.end())
			{
				std::unique_ptr<Texture> texture(new Texture());
				if (!texture->loadFromFile(IMAGES_FOLDER + file))
					texture.reset();
				preview = this->previews.insert(std::make_pair(file, std::move(texture))).first;
			}
			const Texture* texture = preview->second.get();
			if (texture)
				this->ui.texture(texture, 0, 1, rect(line.x + 4, line.y + 2, line.h - 4, line.h - 4));
			int tx = line.x + line.h + 8;
			this->ui.text(file, tx, line.y + 8, UiColors::TEXT, line.w - (tx - line.x) - 8);
			std::string size = texture ? toText(texture->width()) + "X" + toText(texture->height()) : "NAO ABRE";
			this->ui.text(size, tx, line.y + 26, texture ? UiColors::TEXT_DIM : UiColors::ERROR);
			if (texture && this->ui.clicked(line))
				chosen = IMAGES_FOLDER + file;
		}
		if (this->importFiles.empty())
			this->ui.text("TODAS AS IMAGENS JA ESTAO NO CATALOGO", list.x + 8, list.y + 8, UiColors::TEXT_DIM,
				list.w - 16);
		int my = list.y + list.h + 8;
		this->ui.text("DE OUTRA PASTA: ARRASTE A IMAGEM PARA", x, my, UiColors::TEXT_DIM, box.w - 32);
		this->ui.text("A JANELA (ELA E COPIADA PARA IMAGES/)", x, my + 16, UiColors::TEXT_DIM, box.w - 32);
		if (this->ui.button(rect(box.x + box.w - 136, box.y + box.h - 34, 120, 26), "FECHAR"))
			this->dialog = DialogNone;
		if (!chosen.empty() && this->registerTexture(chosen))
			this->dialog = DialogNone;
	}
	else if (this->dialog == DialogSaveAs)
	{
		this->ui.text("SALVAR COMO (EM MAPS/)", x, y, UiColors::TEXT);
		y += 30;
		UiRect field = rect(x, y, box.w - 32, 28);
		this->ui.fill(field, UiColors::PANEL_DARK);
		this->ui.text(this->fieldText + "_.TXT", field.x + 6, field.y + 7, UiColors::TEXT, field.w - 12);
		if (this->ui.clicked(field))
			this->focus = FocusSaveName;
		y += 36;
		this->ui.text("LETRAS, NUMEROS, - E _   ENTER SALVA", x, y, UiColors::TEXT_DIM, box.w - 32);
		if (this->ui.button(rect(box.x + box.w - 136, box.y + box.h - 34, 120, 26), "CANCELAR"))
		{
			this->dialog = DialogNone;
			this->focus = FocusNone;
		}
	}
	else
	{
		bool discard = this->dialog == DialogDiscard;
		this->ui.text(discard ? "DESCARTAR ALTERACOES NAO SALVAS?" : "O ARQUIVO JA EXISTE. SUBSTITUIR?", x, y + 10,
			UiColors::TEXT, box.w - 32);
		if (!discard)
			this->ui.text(this->pending, x, y + 32, UiColors::TEXT_DIM, box.w - 32);
		if (this->ui.button(rect(box.x + box.w - 270, box.y + box.h - 40, 120, 28), "SIM"))
		{
			if (discard)
				this->doAction(this->pending);
			else
			{
				this->doc.setPath(this->pending);
				this->dialog = DialogNone;
				this->focus = FocusNone;
				this->save();
			}
		}
		if (this->ui.button(rect(box.x + box.w - 136, box.y + box.h - 40, 120, 28), "NAO"))
		{
			this->dialog = discard ? DialogNone : DialogSaveAs;
			if (!discard)
				this->focus = FocusSaveName;
		}
	}
}

void EditorApp::run()
{
	bool first = true;
	while (this->running)
	{
		// Espera entrada (o editor não precisa redesenhar parado); o primeiro quadro desenha logo.
		bool any = this->input.poll(this->window.sdlWindow(), this->window.width(), this->window.height(), first ? 0 : 500);
		first = false;
		if (this->input.quit)
		{
			this->input.quit = false;
			this->requestAction("quit");
		}
		this->input.startText(this->focus != FocusNone);
		if (!any && this->running)
			continue;

		// Arquivo solto na janela: copia para images/ e registra como textura.
		for (std::size_t i = 0; i < this->input.dropped.size(); ++i)
			this->importDropped(this->input.dropped[i]);

		// Clique fora do campo do nome confirma o nome.
		if (this->focus == FocusName && this->input.leftPressed)
			this->commitName();
		this->handleKeys();

		Layout l = this->layout();
		if (!this->viewFitted)
			this->fitView(l.view);

		this->ui.beginFrame(this->window.width(), this->window.height(), this->input);
		bool modal = this->dialog != DialogNone;
		this->ui.setInputEnabled(!modal);
		if (!modal)
			this->handleGrid(l.view);
		this->drawGrid(l.view);
		this->drawLeft(l.left);
		this->drawRight(l.right);
		this->drawTopBar(l.top);
		this->validate();
		this->drawMessages(l.messages);
		this->drawStatus(l.status, l.view);
		this->ui.setInputEnabled(true);
		this->drawDialog();
		this->ui.endFrame();
		this->window.swap();
	}
	this->input.startText(false);
}
