// mapcheck: valida mapas sem abrir o jogo. Usa só a biblioteca de formato (src/map/),
// a mesma que o jogo e o futuro editor usam.
//
//   ./mapcheck [--catalog data/textures.txt] [--items data/items.txt] [--enemies data/enemies.txt] [--weapons data/weapons.txt] [--sounds data/sounds.txt] mapa.txt [mais mapas...]
//
// --sounds confere o catálogo de sons (eventos, nomes de armas/inimigos/itens dos catálogos passados e arquivos).
//
// --migrar [--saida pasta]: grava cada mapa sem erro no formato v1 (no lugar, ou na pasta indicada).
// Precisa de --items e --enemies para trocar as letras dos mapas v0 pelos nomes. Mapa com erro não é gravado.
//
// Código de saída: 0 sem erros (avisos podem existir), 1 se algum mapa tiver erro, 2 uso inválido.
#include "map/catalog.hpp"
#include "map/map_data.hpp"
#include "map/map_parser.hpp"
#include "map/map_validator.hpp"
#include "map/map_writer.hpp"

#include <fstream>
#include <sstream>

#include <iostream>
#include <set>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
	std::string catalogPath;
	std::string itemsPath;
	std::string enemiesPath;
	std::string weaponsPath;
	std::string soundsPath;
	std::string outputDir;
	bool migrate = false;
	std::vector<std::string> maps;
	const char* usage = "uso: mapcheck [--catalog data/textures.txt] [--items data/items.txt] [--enemies data/enemies.txt] [--weapons data/weapons.txt] [--sounds data/sounds.txt] [--migrar [--saida pasta]] mapa.txt [...]";
	for (int i = 1; i < argc; ++i)
	{
		std::string arg = argv[i];
		if (arg == "--catalog" && i + 1 < argc)
			catalogPath = argv[++i];
		else if (arg == "--items" && i + 1 < argc)
			itemsPath = argv[++i];
		else if (arg == "--enemies" && i + 1 < argc)
			enemiesPath = argv[++i];
		else if (arg == "--weapons" && i + 1 < argc)
			weaponsPath = argv[++i];
		else if (arg == "--sounds" && i + 1 < argc)
			soundsPath = argv[++i];
		else if (arg == "--migrar")
			migrate = true;
		else if (arg == "--saida" && i + 1 < argc)
			outputDir = argv[++i];
		else if (arg == "-h" || arg == "--help")
		{
			std::cout << usage << std::endl;
			return 0;
		}
		else
			maps.push_back(arg);
	}
	if (maps.empty() || (!outputDir.empty() && !migrate))
	{
		std::cerr << usage << std::endl;
		return 2;
	}

	std::set<int> textureIds;
	bool hasCatalog = !catalogPath.empty();
	if (hasCatalog)
	{
		std::map<int, std::string> catalog;
		std::vector<MapMessage> messages;
		bool ok = readTextureCatalog(catalogPath, catalog, messages);
		printMapMessages(std::cout, catalogPath, messages);
		if (!ok)
			return 1;
		textureIds = catalogIds(catalog);
	}

	std::map<char, ItemDef> items;
	bool hasItems = !itemsPath.empty();
	if (hasItems)
	{
		std::vector<MapMessage> messages;
		bool ok = readItemCatalog(itemsPath, items, messages);
		printMapMessages(std::cout, itemsPath, messages);
		if (!ok)
			return 1;
	}

	std::map<char, EnemyDef> enemies;
	bool hasEnemies = !enemiesPath.empty();
	if (hasEnemies)
	{
		std::vector<MapMessage> messages;
		bool ok = readEnemyCatalog(enemiesPath, enemies, messages);
		printMapMessages(std::cout, enemiesPath, messages);
		if (!ok)
			return 1;
	}
	if (hasItems && hasEnemies)
	{
		std::vector<MapMessage> messages;
		bool ok = checkCatalogSymbols(items, enemies, messages);
		printMapMessages(std::cout, "catálogos", messages);
		if (!ok)
			return 1;
	}

	std::map<int, WeaponDef> weapons;
	bool hasWeapons = !weaponsPath.empty();
	if (hasWeapons)
	{
		std::vector<MapMessage> messages;
		bool ok = readWeaponCatalog(weaponsPath, weapons, messages);
		printMapMessages(std::cout, weaponsPath, messages);
		if (!ok)
			return 1;
	}

	if (!soundsPath.empty())
	{
		std::map<std::string, std::string> sounds;
		std::vector<MapMessage> messages;
		bool ok = readSoundCatalog(soundsPath, sounds, messages, hasItems ? &items : 0, hasEnemies ? &enemies : 0,
			hasWeapons ? &weapons : 0);
		printMapMessages(std::cout, soundsPath, messages);
		if (!ok)
			return 1;
	}

	MapCatalogs catalogs;
	if (hasCatalog)
		catalogs.textureIds = &textureIds;
	if (hasItems)
		catalogs.items = &items;
	if (hasEnemies)
		catalogs.enemies = &enemies;
	if (hasWeapons)
		catalogs.weapons = &weapons;

	bool anyError = false;
	for (std::size_t i = 0; i < maps.size(); ++i)
	{
		MapData map;
		std::vector<MapMessage> messages;
		if (loadMapFile(maps[i], map, messages))
		{
			resolveMapObjects(map, catalogs, messages);
			validateMap(map, catalogs, messages);
		}
		std::ostringstream migrated;
		if (migrate && !hasMapErrors(messages))
			writeMap(map, migrated, messages);
		printMapMessages(std::cout, maps[i], messages);
		if (messages.empty())
			std::cout << maps[i] << ": ok" << std::endl;
		if (hasMapErrors(messages))
		{
			anyError = true;
			if (migrate)
				std::cout << maps[i] << ": não migrado (corrija os erros)" << std::endl;
			continue;
		}
		if (!migrate)
			continue;
		std::string target = maps[i];
		if (!outputDir.empty())
		{
			std::size_t slash = target.find_last_of("/\\");
			target = outputDir + "/" + (slash == std::string::npos ? target : target.substr(slash + 1));
		}
		std::ofstream file(target.c_str(), std::ios::binary);
		file << migrated.str();
		if (!file)
		{
			std::cout << target << ": erro: não foi possível gravar" << std::endl;
			anyError = true;
		}
		else
			std::cout << maps[i] << ": gravado em v1 -> " << target << std::endl;
	}
	return anyError ? 1 : 0;
}
