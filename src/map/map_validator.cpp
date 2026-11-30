#include "map/map_validator.hpp"

#include <fstream>
#include <set>
#include <sstream>
#include <utility>

namespace
{
	std::string toString(int value)
	{
		std::ostringstream oss;
		oss << value;
		return oss.str();
	}

	// v0: "coluna linha" 1-based, como num editor de texto. v1: a célula como os objetos a escrevem
	// ("célula 3 1", a partir de 0), para a mensagem bater com o arquivo.
	std::string cellName(const MapData& map, int col, int row)
	{
		if (map.version >= 1)
			return "célula " + toString(col) + " " + toString(row);
		return "coluna " + toString(col + 1) + ", linha " + toString(row + 1) + " da grade";
	}

	bool insideRow(const MapData& map, int col, int row)
	{
		return row >= 0 && row < static_cast<int>(map.rows.size())
			&& col >= 0 && col < static_cast<int>(map.rows[static_cast<std::size_t>(row)].size());
	}

	const char* kindName(MapObject::Kind kind)
	{
		switch (kind)
		{
			case MapObject::Spawn: return "spawn";
			case MapObject::Door: return "porta";
			case MapObject::Exit: return "saída";
			case MapObject::Enemy: return "inimigo";
			case MapObject::Item: return "item";
			default: return "objeto";
		}
	}

	// Nome com que o objeto é citado nas mensagens ("inimigo 'soldado'", "spawn").
	std::string objectName(const MapObject& object)
	{
		std::string text = kindName(object.kind);
		if (!object.name.empty())
			text += " '" + object.name + "'";
		else if (object.kind == MapObject::Symbol)
			text += std::string(" '") + object.symbol + "'";
		return text;
	}

	// Nome da diretiva de textura como o mapa escreve (v1 usa door_texture etc.).
	std::string textureDirective(const MapData& map, const std::string& name)
	{
		return map.version >= 1 ? name + "_texture" : name;
	}

	void checkSpawns(const MapData& map, std::vector<MapMessage>& messages)
	{
		bool first = true;
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (object.kind != MapObject::Spawn)
				continue;
			if (!first)
				addMapWarning(messages, object.line, "spawn extra ignorado na " + cellName(map, object.col, object.row)
					+ " (vale o primeiro)");
			first = false;
		}
		if (map.spawnCol < 0)
			addMapError(messages, 0, map.version >= 1 ? "mapa sem spawn (use 'spawn <coluna> <linha>')" : "mapa sem spawn (P)");
	}

	// Objetos dentro da grade, fora de paredes, e porta/saída sem dividir a célula com outro objeto.
	void checkPlacement(const MapData& map, std::vector<MapMessage>& messages)
	{
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (!insideRow(map, object.col, object.row))
			{
				addMapError(messages, object.line, objectName(object) + " fora da grade (célula "
					+ toString(object.col) + " " + toString(object.row) + "; a grade começa em 0 0)");
				continue;
			}
			char cell = map.rows[static_cast<std::size_t>(object.row)][static_cast<std::size_t>(object.col)];
			if (isMapWallCell(cell))
			{
				addMapError(messages, object.line, objectName(object) + " em cima de parede na "
					+ cellName(map, object.col, object.row));
				continue;
			}
			for (std::size_t j = 0; j < i; ++j)
			{
				const MapObject& other = map.objects[j];
				if (other.col != object.col || other.row != object.row)
					continue;
				bool solid = object.kind == MapObject::Door || object.kind == MapObject::Exit
					|| other.kind == MapObject::Door || other.kind == MapObject::Exit;
				if (solid)
					addMapError(messages, object.line, objectName(object) + " na mesma célula de "
						+ objectName(other) + " (" + cellName(map, object.col, object.row) + "); porta e saída ocupam a célula inteira");
				else if (object.kind != MapObject::Spawn || other.kind != MapObject::Spawn)
					addMapWarning(messages, object.line, objectName(object) + " na mesma célula de "
						+ objectName(other) + " (" + cellName(map, object.col, object.row) + ")");
				break;
			}
		}
	}

	void checkRectangular(const MapData& map, std::vector<MapMessage>& messages)
	{
		if (map.rows.empty())
			return;
		std::size_t width = map.rows[0].size();
		for (std::size_t row = 1; row < map.rows.size(); ++row)
		{
			if (map.rows[row].size() != width)
			{
				addMapWarning(messages, map.rowLines[row], "grade não retangular: esta linha tem "
					+ toString(static_cast<int>(map.rows[row].size())) + " colunas, a primeira tem "
					+ toString(static_cast<int>(width)));
				return;
			}
		}
	}

	// Flood fill a partir do spawn (portas e itens deixam passar; paredes e saída não).
	// Avisa se uma célula andável encosta fora da grade (mapa aberto) e diz se alguma saída é alcançável.
	bool checkClosed(const MapData& map, const std::vector<std::string>& cells, std::vector<MapMessage>& messages)
	{
		if (map.spawnCol < 0 || !insideRow(map, map.spawnCol, map.spawnRow))
			return true;
		std::vector<std::vector<bool> > seen(cells.size());
		for (std::size_t row = 0; row < cells.size(); ++row)
			seen[row].assign(cells[row].size(), false);

		std::vector<std::pair<int, int> > stack;
		stack.push_back(std::make_pair(map.spawnCol, map.spawnRow));
		seen[static_cast<std::size_t>(map.spawnRow)][static_cast<std::size_t>(map.spawnCol)] = true;
		const int dc[4] = {1, -1, 0, 0};
		const int dr[4] = {0, 0, 1, -1};
		bool warnedOpen = false;
		bool exitReached = false;

		while (!stack.empty())
		{
			int col = stack.back().first;
			int row = stack.back().second;
			stack.pop_back();
			for (int i = 0; i < 4; ++i)
			{
				int nc = col + dc[i];
				int nr = row + dr[i];
				if (!insideRow(map, nc, nr))
				{
					if (!warnedOpen)
						addMapWarning(messages, map.rowLines[static_cast<std::size_t>(row)],
							"mapa aberto: dá para sair da grade pela " + cellName(map, col, row)
							+ " (feche com parede)");
					warnedOpen = true;
					continue;
				}
				std::size_t r = static_cast<std::size_t>(nr);
				std::size_t c = static_cast<std::size_t>(nc);
				char cell = cells[r][c];
				if (isMapExitCell(cell))
					exitReached = true;
				if (seen[r][c] || isMapSolidCell(cell))
					continue;
				seen[r][c] = true;
				stack.push_back(std::make_pair(nc, nr));
			}
		}
		return exitReached;
	}

	// Linha do primeiro objeto do tipo (porta: comum ou trancada). 0 = não há.
	int firstObjectLine(const MapData& map, MapObject::Kind kind, bool locked)
	{
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (object.kind == kind && (kind != MapObject::Door || object.locked == locked))
				return object.line;
		}
		return 0;
	}

	void checkDoors(const MapData& map, std::vector<MapMessage>& messages)
	{
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (object.kind != MapObject::Door || !insideRow(map, object.col, object.row))
				continue;
			if (mapDoorAxis(map, object.col, object.row) == DoorAxisNone)
				addMapWarning(messages, object.line, std::string(object.locked ? "porta trancada" : "porta")
					+ " sem paredes em dois lados opostos na " + cellName(map, object.col, object.row));
		}
	}

	// Diretiva de textura opcional (porta, porta trancada, saída): usada sem linha, ou linha sem uso.
	void checkObjectDirective(const MapData& map, int used, int directiveLine, const std::string& name,
		const std::string& what, const std::string& fallback, std::vector<MapMessage>& messages)
	{
		std::string directive = textureDirective(map, name);
		if (used > 0 && directiveLine == 0)
			addMapWarning(messages, used, what + " sem linha '" + directive + " <id>'; usando " + fallback);
		if (used == 0 && directiveLine > 0)
			addMapWarning(messages, directiveLine, "'" + directive + "' definido mas o mapa não tem " + what);
	}

	void checkExit(const MapData& map, bool exitReached, std::vector<MapMessage>& messages)
	{
		int exitLine = firstObjectLine(map, MapObject::Exit, false);
		if (exitLine > 0 && !exitReached && map.spawnCol >= 0)
			addMapWarning(messages, exitLine, "nenhum interruptor de saída é alcançável a partir do spawn");
		if (map.nextLine > 0 && exitLine == 0)
			addMapWarning(messages, map.nextLine, "'next' definido mas o mapa não tem saída");
		if (map.nextLine > 0)
		{
			std::ifstream next(map.nextMapPath.c_str());
			if (!next)
				addMapWarning(messages, map.nextLine, "próximo mapa '" + map.nextMapPath + "' não encontrado");
		}
	}

	bool missingTexture(const MapCatalogs& catalogs, int textureId)
	{
		return catalogs.textureIds && catalogs.textureIds->find(textureId) == catalogs.textureIds->end();
	}

	// Inimigos e itens da lista: nome no catálogo, sprite, arma e drop. Avisa uma vez por nome.
	void checkObjects(const MapData& map, const MapCatalogs& catalogs, std::vector<MapMessage>& messages)
	{
		std::set<std::string> seen;
		bool hasKey = false;
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (object.kind == MapObject::Item && catalogs.items)
			{
				const ItemDef* item = findItemByName(*catalogs.items, object.name);
				if (item && item->effect == ItemDef::Key)
					hasKey = true;
				if (!seen.insert("i" + object.name).second)
					continue;
				if (!item)
				{
					addMapWarning(messages, object.line, "item '" + object.name
						+ "' não existe em data/items.txt; ignorado");
					continue;
				}
				if (missingTexture(catalogs, item->textureId))
					addMapWarning(messages, object.line, "textura " + toString(item->textureId)
						+ " do item '" + item->name + "' não existe no catálogo de texturas");
				if (item->effect == ItemDef::Weapon && catalogs.weapons
					&& catalogs.weapons->find(item->amount) == catalogs.weapons->end())
					addMapWarning(messages, object.line, "item '" + item->name + "' dá a arma do slot "
						+ toString(item->amount) + ", que não existe em data/weapons.txt");
			}
			else if (object.kind == MapObject::Enemy && catalogs.enemies)
			{
				if (!seen.insert("e" + object.name).second)
					continue;
				const EnemyDef* enemy = findEnemyByName(*catalogs.enemies, object.name);
				if (!enemy)
				{
					addMapWarning(messages, object.line, "inimigo '" + object.name
						+ "' não existe em data/enemies.txt; ignorado");
					continue;
				}
				if (missingTexture(catalogs, enemy->textureId))
					addMapWarning(messages, object.line, "textura " + toString(enemy->textureId)
						+ " do inimigo '" + enemy->name + "' não existe no catálogo de texturas");
				if (enemy->drop != '\0' && catalogs.items && catalogs.items->find(enemy->drop) == catalogs.items->end())
					addMapWarning(messages, object.line, "drop '" + std::string(1, enemy->drop) + "' do inimigo '"
						+ enemy->name + "' não existe no catálogo de itens");
			}
		}
		int locked = firstObjectLine(map, MapObject::Door, true);
		if (catalogs.items && locked > 0 && !hasKey)
			addMapWarning(messages, locked, "porta trancada sem nenhuma chave no mapa");
	}

	void checkSymbols(const MapData& map, std::vector<MapMessage>& messages)
	{
		bool used[10] = {false, false, false, false, false, false, false, false, false, false};
		int firstLine[10] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
		for (std::size_t row = 0; row < map.rows.size(); ++row)
		{
			const std::string& cells = map.rows[row];
			for (std::size_t col = 0; col < cells.size(); ++col)
			{
				char cell = cells[col];
				int index = -1;
				if (cell == '#')
					index = 9;
				else if (cell >= '1' && cell <= '9')
					index = cell - '1';
				if (index >= 0 && !used[index])
				{
					used[index] = true;
					firstLine[index] = map.rowLines[row];
				}
			}
		}

		for (int i = 0; i < 9; ++i)
		{
			std::string symbol(1, static_cast<char>('1' + i));
			if (used[i] && map.symbolTextures[i] == 0)
				addMapWarning(messages, firstLine[i], "símbolo '" + symbol + "' sem linha 'wall " + symbol
					+ " <id>'; usando a textura de '#' (" + toString(map.wallTexture) + ")");
			if (!used[i] && map.symbolLines[i] > 0)
				addMapWarning(messages, map.symbolLines[i], "'wall " + symbol + "' definido mas o símbolo '"
					+ symbol + "' não aparece na grade");
		}
		if (used[9] && map.wallLine == 0)
			addMapWarning(messages, 0, "mapa sem linha 'wall <id>'; '#' usa a textura "
				+ toString(map.wallTexture));
	}

	void checkTextureId(const std::set<int>& known, int textureId, int line, const std::string& what,
		std::vector<MapMessage>& messages)
	{
		if (known.find(textureId) == known.end())
			addMapWarning(messages, line, "textura " + toString(textureId) + " de " + what
				+ " não existe no catálogo de texturas");
	}

	void checkTextures(const MapData& map, const std::set<int>& known, std::vector<MapMessage>& messages)
	{
		checkTextureId(known, map.wallTexture, map.wallLine, "'wall'", messages);
		for (int i = 0; i < 9; ++i)
		{
			if (map.symbolLines[i] > 0)
				checkTextureId(known, map.symbolTextures[i], map.symbolLines[i],
					"'wall " + std::string(1, static_cast<char>('1' + i)) + "'", messages);
		}
		checkTextureId(known, map.floorTexture, map.floorLine, "'floor'", messages);
		checkTextureId(known, map.ceilingTexture, map.ceilingLine, "'ceiling'", messages);
		if (map.doorLine > 0)
			checkTextureId(known, map.doorTexture, map.doorLine, "'" + textureDirective(map, "door") + "'", messages);
		if (map.lockedLine > 0)
			checkTextureId(known, map.lockedTexture, map.lockedLine, "'" + textureDirective(map, "locked") + "'", messages);
		if (map.exitLine > 0)
			checkTextureId(known, map.exitTexture, map.exitLine, "'" + textureDirective(map, "exit") + "'", messages);
	}
}

MapCatalogs::MapCatalogs()
	: textureIds(0), items(0), enemies(0), weapons(0)
{}

void resolveMapObjects(MapData& map, const MapCatalogs& catalogs, std::vector<MapMessage>& messages)
{
	if (!catalogs.items && !catalogs.enemies)
		return;
	bool warned[26] = {false};
	std::vector<MapObject> kept;
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		MapObject object = map.objects[i];
		if (object.kind == MapObject::Symbol)
		{
			char symbol = object.symbol;
			std::map<char, ItemDef>::const_iterator item;
			std::map<char, EnemyDef>::const_iterator enemy;
			if (catalogs.items && (item = catalogs.items->find(symbol)) != catalogs.items->end())
			{
				object.kind = MapObject::Item;
				object.name = item->second.name;
			}
			else if (catalogs.enemies && (enemy = catalogs.enemies->find(symbol)) != catalogs.enemies->end())
			{
				object.kind = MapObject::Enemy;
				object.name = enemy->second.name;
			}
			else
			{
				if (symbol >= 'A' && symbol <= 'Z' && !warned[symbol - 'A'])
					addMapWarning(messages, object.line, std::string("letra '") + symbol
						+ "' não é item nem inimigo nos catálogos; a célula fica vazia");
				if (symbol >= 'A' && symbol <= 'Z')
					warned[symbol - 'A'] = true;
				continue;
			}
		}
		kept.push_back(object);
	}
	map.objects = kept;
}

bool validateMap(const MapData& map, const MapCatalogs& catalogs, std::vector<MapMessage>& messages)
{
	std::size_t before = messages.size();
	std::vector<std::string> cells = mapCells(map);
	checkSpawns(map, messages);
	checkPlacement(map, messages);
	checkRectangular(map, messages);
	bool exitReached = checkClosed(map, cells, messages);
	checkSymbols(map, messages);
	checkDoors(map, messages);
	int doorUsed = firstObjectLine(map, MapObject::Door, false);
	int lockedUsed = firstObjectLine(map, MapObject::Door, true);
	checkObjectDirective(map, doorUsed, map.doorLine, "door", "porta", "a textura de '#'", messages);
	checkObjectDirective(map, lockedUsed, map.lockedLine, "locked", "porta trancada",
		map.doorLine > 0 ? "a textura de '" + textureDirective(map, "door") + "'" : "a textura de '#'", messages);
	checkObjectDirective(map, firstObjectLine(map, MapObject::Exit, false), map.exitLine, "exit", "saída",
		"a textura de '#'", messages);
	checkExit(map, exitReached, messages);
	checkObjects(map, catalogs, messages);
	if (catalogs.textureIds)
		checkTextures(map, *catalogs.textureIds, messages);

	for (std::size_t i = before; i < messages.size(); ++i)
		if (messages[i].level == MapMessage::Error)
			return false;
	return true;
}
