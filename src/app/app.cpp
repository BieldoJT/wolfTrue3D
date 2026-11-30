#include "app/app.hpp"
#include "game/combat.hpp"
#include "map/map_data.hpp"
#include "map/map_files.hpp"
#include "map/map_parser.hpp"
#include "map/map_validator.hpp"

#include <SDL.h>
#include <glad/glad.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <set>
#include <stdexcept>
#include <vector>

namespace
{
	const char* TEXTURE_CATALOG = "data/textures.txt";
	const char* ITEM_CATALOG = "data/items.txt";
	const char* ENEMY_CATALOG = "data/enemies.txt";
	const char* WEAPON_CATALOG = "data/weapons.txt";
	const char* SOUND_CATALOG = "data/sounds.txt";
	const char* SETTINGS_FILE = "settings.txt";
	const char* MAPS_FOLDER = "maps";
	const float MAX_DELTA = 0.05f;

	std::string upper(std::string text)
	{
		for (std::size_t i = 0; i < text.size(); ++i)
			if (text[i] >= 'a' && text[i] <= 'z')
				text[i] = static_cast<char>(text[i] - 'a' + 'A');
		return text;
	}
}

App::App(const std::string& mapPath)
	: settings(loadSettings(SETTINGS_FILE)),
	  window(settings.resolution, settings.mode),
	  shader("shaders/vertexShader.glsl", "shaders/fragmentShader.glsl"),
	  firstMapPath(mapPath),
	  menuOpen(false),
	  gameOver(false),
	  dead(false),
	  choosingMap(false),
	  mapMenuFromOptions(false)
{
	std::srand(static_cast<unsigned int>(std::time(0)));
	this->settings.mode = this->window.displayMode();	// o modo salvo pode ter sido recusado
	this->input.attachWindow(this->window.sdlWindow());
	if (!this->textures.load(TEXTURE_CATALOG))
		throw std::runtime_error("Não foi possível carregar o catálogo de texturas");
	this->loadCatalogs();

	if (mapPath.empty())
	{
		this->openMapMenu(false);
		return;
	}
	this->input.captureMouse(true);
	if (!this->loadLevel(mapPath, this->initialLoadout()))
		throw std::runtime_error("Não foi possível carregar o mapa: " + mapPath);
}

void App::openMapMenu(bool fromOptions)
{
	std::set<int> textureIds = this->textures.ids();
	MapCatalogs catalogs;
	catalogs.textureIds = &textureIds;
	catalogs.items = &this->items;
	catalogs.enemies = &this->enemyDefs;
	catalogs.weapons = &this->weaponDefs;
	// VOLTAR só existe com uma partida por trás (pausada, ou nas telas de fim e de morte).
	bool inGame = !this->currentMapPath.empty();
	this->mapMenu.open(MAPS_FOLDER, catalogs, inGame, this->currentMapPath);
	this->choosingMap = true;
	this->mapMenuFromOptions = fromOptions;
	if (this->menuOpen)
		saveSettings(SETTINGS_FILE, this->settings);
	this->menuOpen = false;
	this->input.captureMouse(false);
}

void App::updateMapMenu()
{
	// Ctrl não prende o mouse aqui: o menu é de mouse livre.
	if (this->input.mouseCaptured)
		this->input.captureMouse(false);
	MapMenu::Action action = this->mapMenu.update(this->input, this->window);
	if (action == MapMenu::Play)
	{
		std::string path = this->mapMenu.chosenPath();
		if (!this->loadLevel(path, this->initialLoadout()))
		{
			this->mapMenu.setError("NAO FOI POSSIVEL CARREGAR " + MapFiles::fileOf(path));
			return;
		}
		this->firstMapPath = path;	// ENTER na tela de fim recomeça daqui
		this->gameOver = false;
		this->choosingMap = false;
		this->input.captureMouse(true);
		// Clique que escolheu o mapa não vira tiro.
		if (WeaponInventory* weapons = this->scene.weapons.get(this->scene.player))
			weapons->triggerReady = false;
	}
	else if (action == MapMenu::Back)
	{
		this->choosingMap = false;
		// Das opções: o mouse livre reabre o menu de opções no próximo quadro. Das telas de fim/morte: volta a elas.
		this->input.captureMouse(!this->mapMenuFromOptions);
	}
}

void App::loadCatalogs()
{
	std::vector<MapMessage> messages;
	bool ok = readItemCatalog(ITEM_CATALOG, this->items, messages);
	printMapMessages(std::cerr, ITEM_CATALOG, messages);
	messages.clear();
	ok = readEnemyCatalog(ENEMY_CATALOG, this->enemyDefs, messages) && ok;
	printMapMessages(std::cerr, ENEMY_CATALOG, messages);
	messages.clear();
	ok = readWeaponCatalog(WEAPON_CATALOG, this->weaponDefs, messages) && ok;
	printMapMessages(std::cerr, WEAPON_CATALOG, messages);
	messages.clear();
	ok = checkCatalogSymbols(this->items, this->enemyDefs, messages) && ok;
	printMapMessages(std::cerr, "data/", messages);
	if (!ok)
		throw std::runtime_error("Catálogo de itens, inimigos ou armas com erro");

	// Som é opcional: catálogo com erro só avisa, e o que carregou toca.
	messages.clear();
	std::map<std::string, std::string> sounds;
	readSoundCatalog(SOUND_CATALOG, sounds, messages, &this->items, &this->enemyDefs, &this->weaponDefs);
	printMapMessages(std::cerr, SOUND_CATALOG, messages);
	this->audio.loadCatalog(sounds);
	this->audio.setVolume(this->settings.volume);
}

void App::playSounds()
{
	std::vector<SoundEvent>& sounds = this->scene.events().sounds;
	if (sounds.empty())
		return;
	const Transform* transform = this->scene.transforms.get(this->scene.player);
	const Camera* camera = this->scene.cameras.get(this->scene.player);
	if (transform && camera)
		this->audio.setListener(transform->position.x, transform->position.z, camera->yaw);
	for (std::size_t i = 0; i < sounds.size(); ++i)
		this->audio.play(sounds[i].event, sounds[i].name, sounds[i].positional, sounds[i].x, sounds[i].z);
	sounds.clear();
}

PlayerLoadout App::initialLoadout() const
{
	// Começa com a primeira arma do catálogo (menor slot), pente cheio.
	PlayerLoadout loadout;
	const WeaponDef& first = this->weaponDefs.begin()->second;
	loadout.weapons.owned[first.slot] = true;
	loadout.weapons.clip[first.slot] = first.magazine;
	loadout.weapons.current = first.slot;
	return loadout;
}

PlayerLoadout App::currentLoadout()
{
	PlayerLoadout loadout = this->levelStart;
	if (const Health* health = this->scene.healths.get(this->scene.player))
		loadout.health = health->hp;
	if (const PlayerStats* stats = this->scene.playerStats.get(this->scene.player))
		loadout.stats = *stats;
	if (const WeaponInventory* weapons = this->scene.weapons.get(this->scene.player))
		loadout.weapons = *weapons;
	return loadout;
}

bool App::loadLevel(const std::string& mapPath, const PlayerLoadout& loadout)
{
	MapData map;
	std::vector<MapMessage> messages;
	std::set<int> textureIds = this->textures.ids();
	MapCatalogs catalogs;
	catalogs.textureIds = &textureIds;
	catalogs.items = &this->items;
	catalogs.enemies = &this->enemyDefs;
	catalogs.weapons = &this->weaponDefs;
	if (loadMapFile(mapPath, map, messages))
	{
		resolveMapObjects(map, catalogs, messages);	// mapas v0: letras -> itens e inimigos pelo nome
		validateMap(map, catalogs, messages);
	}
	printMapMessages(std::cerr, mapPath, messages);
	if (hasMapErrors(messages))
		return false;

	// Estado "limpo" de entrada na fase: sem chave, sem recarga/tiro pela metade.
	PlayerLoadout carried = loadout;
	carried.stats.hasKey = false;
	carried.weapons.reloadTimer = 0.0f;
	carried.weapons.cooldown = 0.0f;
	carried.weapons.flashTimer = 0.0f;
	carried.weapons.triggerReady = false;
	if (carried.weapons.switchTimer > 0.0f)
		carried.weapons.current = carried.weapons.pendingSlot;
	carried.weapons.switchTimer = 0.0f;
	carried.weapons.moveBlend = 0.0f;
	carried.weapons.bloom = 0.0f;
	carried.weapons.shotCount = 0;
	carried.weapons.sprayIndex = 0;
	carried.weapons.recoilX = 0.0f;
	carried.weapons.recoilY = 0.0f;
	carried.weapons.viewX = 0.0f;
	carried.weapons.viewY = 0.0f;
	this->levelStart = carried;

	this->scene.clear();
	// Semente dos tiros da fase (num jogo em rede viria do servidor).
	this->scene.sessionSeed = (static_cast<unsigned int>(std::rand()) << 16) ^ static_cast<unsigned int>(std::rand());
	this->mapBuild.build(this->scene, map, this->items, this->enemyDefs, carried);
	if (Camera* camera = this->scene.cameras.get(this->scene.player))
		camera->mouseSensitivity = this->settings.mouseSensitivity;
	this->currentMapPath = mapPath;
	this->nextMapPath = map.nextMapPath;
	this->dead = false;
	std::cout << "Mapa carregado: " << mapPath << std::endl;
	return true;
}

void App::finishLevel()
{
	PlayerLoadout loadout = this->currentLoadout();
	if (this->nextMapPath.empty())
	{
		this->gameOver = true;
		return;
	}
	std::string next = this->nextMapPath;
	if (!this->loadLevel(next, loadout))
	{
		std::cerr << "Não foi possível carregar o próximo mapa: " << next << std::endl;
		this->gameOver = true;
	}
}

void App::updateMenu()
{
	bool open = !this->input.mouseCaptured;
	if (open && !this->menuOpen)
		this->optionsMenu.open(this->window, this->settings);
	if (!open && this->menuOpen)
		saveSettings(SETTINGS_FILE, this->settings);
	this->menuOpen = open;
	if (!open)
		return;

	OptionsMenu::Action action = this->optionsMenu.update(this->input, this->window, this->settings);
	if (action == OptionsMenu::Close)
	{
		this->input.captureMouse(true);
		this->menuOpen = false;
		saveSettings(SETTINGS_FILE, this->settings);
	}
	else if (action == OptionsMenu::Save)
		saveSettings(SETTINGS_FILE, this->settings);
	else if (action == OptionsMenu::Maps)
	{
		this->openMapMenu(true);
		return;
	}

	if (Camera* camera = this->scene.cameras.get(this->scene.player))
		camera->mouseSensitivity = this->settings.mouseSensitivity;
	this->audio.setVolume(this->settings.volume);
	// Clique que fechou o menu não vira tiro.
	if (!this->menuOpen)
		if (WeaponInventory* weapons = this->scene.weapons.get(this->scene.player))
			if (action == OptionsMenu::Close)
				weapons->triggerReady = false;
}

void App::drawMenu()
{
	if (this->menuOpen)
		this->optionsMenu.draw(this->window, this->settings);
}

void App::drawHud()
{
	const Health* health = this->scene.healths.get(this->scene.player);
	const PlayerStats* stats = this->scene.playerStats.get(this->scene.player);
	const WeaponInventory* weapons = this->scene.weapons.get(this->scene.player);
	if (!health || !stats || !weapons)
		return;
	std::string weaponName;
	std::map<int, WeaponDef>::const_iterator it = this->weaponDefs.find(weapons->current);
	if (it != this->weaponDefs.end())
		weaponName = upper(it->second.name);
	// Dispersão atual em graus -> pixels na tela (mesma projeção da câmera).
	float gap = 0.0f;
	const Camera* camera = this->scene.cameras.get(this->scene.player);
	if (it != this->weaponDefs.end() && camera)
	{
		float spread = Combat::currentSpread(it->second.spreadStill, it->second.spreadMoving, weapons->moveBlend)
			+ weapons->bloom;
		float focal = 0.5f * static_cast<float>(this->window.height())
			/ std::tan(glm::radians(camera->fovDegrees) * 0.5f);
		gap = std::tan(glm::radians(spread)) * focal;
	}
	this->hud.draw(this->window, *health, *stats, *weapons, weaponName, gap, this->scene.events());
}

void App::run()
{
	Uint64 last = SDL_GetPerformanceCounter();
	Uint64 frequency = SDL_GetPerformanceFrequency();

	while (!this->input.quit)
	{
		Uint64 now = SDL_GetPerformanceCounter();
		float dt = static_cast<float>(now - last) / static_cast<float>(frequency);
		last = now;
		if (dt > MAX_DELTA)
			dt = MAX_DELTA;

		this->input.poll();
		if (this->choosingMap)
		{
			// Quadro do menu: a tecla ou o clique que escolheu não passa para o jogo nem para as telas de fim/morte.
			this->updateMapMenu();
			if (this->choosingMap)
			{
				glViewport(0, 0, this->window.width(), this->window.height());
				this->mapMenu.draw(this->window);
				this->window.swap();
			}
			continue;
		}
		this->updateMenu();
		if (this->choosingMap)
			continue;

		if (this->gameOver || this->dead)
		{
			if (!this->menuOpen && this->input.mapsKey)
			{
				this->openMapMenu(false);
				continue;
			}
			if (!this->menuOpen && this->input.confirm)
			{
				if (this->gameOver && this->loadLevel(this->firstMapPath, this->initialLoadout()))
					this->gameOver = false;
				else if (this->dead)
					this->loadLevel(this->currentMapPath, this->levelStart);
			}
			glViewport(0, 0, this->window.width(), this->window.height());
			if (this->gameOver)
				this->hud.drawGameOver(this->window);
			else
				this->hud.drawDeath(this->window);
			this->drawMenu();
			this->window.swap();
			continue;
		}

		// Com o menu aberto o jogo fica pausado.
		if (!this->menuOpen)
		{
			this->scene.time += dt;
			this->cameraSystem.update(this->scene, this->input, dt);
			this->interactionSystem.update(this->scene, this->input);
			this->weaponSystem.update(this->scene, this->input, dt, this->weaponDefs);
			this->enemySystem.update(this->scene, dt, this->items);
			this->historySystem.record(this->scene);
			this->doorSystem.update(this->scene, dt);
			this->pickupSystem.update(this->scene, this->weaponDefs);
		}
		this->playSounds();	// antes da troca de fase, que limpa os eventos

		GameEvents& events = this->scene.events();
		if (events.messageTimer > 0.0f)
			events.messageTimer -= dt;
		if (events.exitRequested)
		{
			this->finishLevel();
			continue;
		}

		this->renderSystem.draw(this->scene, this->window, this->shader, this->textures, this->weaponDefs,
			this->settings.weaponHand == HandLeft);
		this->drawHud();
		this->drawMenu();
		this->window.swap();

		const Health* health = this->scene.healths.get(this->scene.player);
		if (health && health->hp <= 0)
			this->dead = true;
	}

	this->input.captureMouse(false);
}
