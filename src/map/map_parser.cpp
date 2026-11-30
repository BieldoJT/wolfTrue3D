#include "map/map_parser.hpp"

#include <cmath>
#include <fstream>
#include <sstream>

namespace
{
	void stripCarriageReturn(std::string& text)
	{
		if (!text.empty() && text[text.size() - 1] == '\r')
			text.erase(text.size() - 1);
	}

	bool isComment(const std::string& line)
	{
		return line.size() >= 2 && line[0] == '/' && line[1] == '/';
	}

	// Diretivas começam com letra minúscula; a grade nunca tem minúsculas.
	bool looksLikeDirective(const std::string& line)
	{
		return !line.empty() && line[0] >= 'a' && line[0] <= 'z';
	}

	std::string directiveName(const std::string& line)
	{
		std::size_t end = line.find_first_of(" \t");
		return line.substr(0, end);
	}

	std::string toString(int value)
	{
		std::ostringstream oss;
		oss << value;
		return oss.str();
	}

	// Lê um id de textura (inteiro > 0). Texto depois do id vira aviso, como o parser antigo ignorava.
	bool readTextureId(const std::string& text, int lineNo, int& out, std::vector<MapMessage>& messages)
	{
		std::istringstream iss(text);
		int value = 0;
		if (!(iss >> value) || value <= 0)
			return false;
		std::string rest;
		std::getline(iss, rest);
		if (rest.find_first_not_of(" \t") != std::string::npos)
			addMapWarning(messages, lineNo, "texto extra '" + rest.substr(rest.find_first_not_of(" \t"))
				+ "' ignorado depois do id " + toString(value));
		out = value;
		return true;
	}

	void noteRepeated(std::vector<MapMessage>& messages, int lineNo, int previousLine, const std::string& what)
	{
		if (previousLine > 0)
			addMapWarning(messages, lineNo, "'" + what + "' repetido (linha " + toString(previousLine)
				+ "); vale o último");
	}

	std::string trimmed(const std::string& text)
	{
		std::size_t start = text.find_first_not_of(" \t");
		if (start == std::string::npos)
			return "";
		std::size_t end = text.find_last_not_of(" \t");
		return text.substr(start, end - start + 1);
	}

	bool isTextureDirective(const std::string& name)
	{
		return name == "wall" || name == "floor" || name == "ceiling"
			|| name == "door" || name == "locked" || name == "exit";
	}

	// "key" é o nome interno (door, locked, exit...), "label" o que está escrito no arquivo (no v1,
	// door_texture, locked_texture, exit_texture), usado nas mensagens.
	bool parseTextureDirective(const std::string& name, const std::string& label, const std::string& args,
		int lineNo, MapData& out, std::vector<MapMessage>& messages)
	{
		// Diretivas de um id só: floor, ceiling, door, locked, exit
		int* texture = 0;
		int* textureLine = 0;
		if (name == "floor") { texture = &out.floorTexture; textureLine = &out.floorLine; }
		else if (name == "ceiling") { texture = &out.ceilingTexture; textureLine = &out.ceilingLine; }
		else if (name == "door") { texture = &out.doorTexture; textureLine = &out.doorLine; }
		else if (name == "locked") { texture = &out.lockedTexture; textureLine = &out.lockedLine; }
		else if (name == "exit") { texture = &out.exitTexture; textureLine = &out.exitLine; }
		if (texture)
		{
			int textureId = 0;
			if (!readTextureId(args, lineNo, textureId, messages))
			{
				addMapError(messages, lineNo, "use '" + label + " <id>' (id inteiro maior que zero)");
				return false;
			}
			noteRepeated(messages, lineNo, *textureLine, label);
			*texture = textureId;
			*textureLine = lineNo;
			return true;
		}

		// "wall <id>" define a textura de '#'; "wall <símbolo> <id>" a de '1'-'9'
		std::istringstream iss(args);
		std::string first;
		std::string second;
		iss >> first >> second;
		int textureId = 0;
		if (second.empty())
		{
			if (!readTextureId(first, lineNo, textureId, messages))
			{
				addMapError(messages, lineNo, "use 'wall <id>' ou 'wall <1-9> <id>' (id inteiro maior que zero)");
				return false;
			}
			noteRepeated(messages, lineNo, out.wallLine, "wall");
			out.wallTexture = textureId;
			out.wallLine = lineNo;
			return true;
		}
		if (first.size() != 1 || first[0] < '1' || first[0] > '9'
			|| !readTextureId(args.substr(args.find(first) + 1), lineNo, textureId, messages))
		{
			addMapError(messages, lineNo, "use 'wall <1-9> <id>' (símbolo de 1 a 9, id inteiro maior que zero)");
			return false;
		}
		int index = first[0] - '1';
		noteRepeated(messages, lineNo, out.symbolLines[index], "wall " + first);
		out.symbolTextures[index] = textureId;
		out.symbolLines[index] = lineNo;
		return true;
	}

	bool parseNext(const std::string& args, int lineNo, MapData& out, std::vector<MapMessage>& messages)
	{
		// "next <arquivo>": próximo mapa, relativo à pasta deste mapa
		std::string next = trimmed(args);
		if (next.empty())
		{
			addMapError(messages, lineNo, "use 'next <arquivo do próximo mapa>'");
			return false;
		}
		noteRepeated(messages, lineNo, out.nextLine, "next");
		out.nextMap = next;
		out.nextMapPath = next;
		out.nextLine = lineNo;
		return true;
	}

	std::vector<std::string> tokens(const std::string& text)
	{
		std::istringstream iss(text);
		std::vector<std::string> out;
		std::string token;
		while (iss >> token)
			out.push_back(token);
		return out;
	}

	// Inteiro >= 0 sem mais nada (coordenada de objeto).
	bool readCoordinate(const std::string& text, int& out)
	{
		if (text.empty() || text.size() > 6)
			return false;
		int value = 0;
		for (std::size_t i = 0; i < text.size(); ++i)
		{
			if (text[i] < '0' || text[i] > '9')
				return false;
			value = value * 10 + (text[i] - '0');
		}
		out = value;
		return true;
	}

	bool readNumber(const std::string& text, float& out)
	{
		std::istringstream iss(text);
		float value = 0.0f;
		std::string rest;
		if (text.empty() || !(iss >> value) || (iss >> rest))
			return false;
		out = value;
		return true;
	}

	bool isObjectDirective(const std::string& name)
	{
		return name == "spawn" || name == "door" || name == "exit" || name == "enemy" || name == "item";
	}

	std::string objectUsage(const std::string& name)
	{
		if (name == "spawn")
			return "spawn <coluna> <linha> [dir=graus]";
		if (name == "door")
			return "door <coluna> <linha> [locked]";
		if (name == "exit")
			return "exit <coluna> <linha>";
		if (name == "enemy")
			return "enemy <nome> <coluna> <linha> [dir=graus]";
		return "item <nome> <coluna> <linha>";
	}

	// Objeto do formato v1: "spawn|door|exit col lin ..." ou "enemy|item nome col lin ...".
	bool parseObject(const std::string& name, const std::string& args, int lineNo, MapData& out,
		std::vector<MapMessage>& messages)
	{
		std::vector<std::string> words = tokens(args);
		MapObject object;
		object.line = lineNo;
		std::size_t first = 0;
		if (name == "spawn") object.kind = MapObject::Spawn;
		else if (name == "door") object.kind = MapObject::Door;
		else if (name == "exit") object.kind = MapObject::Exit;
		else if (name == "enemy") object.kind = MapObject::Enemy;
		else object.kind = MapObject::Item;
		if (object.kind == MapObject::Enemy || object.kind == MapObject::Item)
		{
			if (words.empty())
			{
				addMapError(messages, lineNo, "use '" + objectUsage(name) + "'");
				return false;
			}
			object.name = words[0];
			first = 1;
		}
		if (words.size() < first + 2 || !readCoordinate(words[first], object.col)
			|| !readCoordinate(words[first + 1], object.row))
		{
			addMapError(messages, lineNo, "use '" + objectUsage(name) + "' (coluna e linha inteiras, a partir de 0)");
			return false;
		}
		bool takesDir = object.kind == MapObject::Spawn || object.kind == MapObject::Enemy;
		for (std::size_t i = first + 2; i < words.size(); ++i)
		{
			const std::string& word = words[i];
			std::size_t equals = word.find('=');
			if (word == "locked")
			{
				if (object.kind == MapObject::Door)
					object.locked = true;
				else
					addMapWarning(messages, lineNo, "'locked' só vale para 'door'; ignorado");
			}
			else if (word.compare(0, 4, "dir=") == 0)
			{
				float dir = 0.0f;
				if (!readNumber(word.substr(4), dir))
				{
					addMapError(messages, lineNo, "direção '" + word + "' inválida (use dir=graus, ex.: dir=90)");
					return false;
				}
				if (!takesDir)
				{
					addMapWarning(messages, lineNo, "'dir' só vale para 'spawn' e 'enemy'; ignorado");
					continue;
				}
				dir = std::fmod(dir, 360.0f);
				if (dir < 0.0f)
					dir += 360.0f;
				object.hasDir = true;
				object.dir = dir;
			}
			else if (equals != std::string::npos)
				addMapWarning(messages, lineNo, "parâmetro '" + word.substr(0, equals) + "' desconhecido; ignorado");
			else
				addMapWarning(messages, lineNo, "texto extra '" + word + "' ignorado");
		}
		out.objects.push_back(object);
		return true;
	}

	// Linha da grade de um mapa v0: letras viram objetos e a célula fica '.'.
	bool parseRowV0(std::string line, int lineNo, MapData& out, std::vector<MapMessage>& messages)
	{
		bool ok = true;
		int row = static_cast<int>(out.rows.size());
		for (std::size_t col = 0; col < line.size(); ++col)
		{
			char cell = line[col];
			int c = static_cast<int>(col);
			if (!isMapGridChar(cell))
			{
				addMapError(messages, lineNo, std::string("caractere inválido '") + cell
					+ "' na grade (coluna " + toString(c + 1) + ")");
				ok = false;
				continue;
			}
			if (cell == 'P')
				out.objects.push_back(MapObject(MapObject::Spawn, c, row, lineNo));
			else if (isMapDoorCell(cell))
			{
				MapObject door(MapObject::Door, c, row, lineNo);
				door.locked = cell == 'L';
				out.objects.push_back(door);
			}
			else if (isMapExitCell(cell))
				out.objects.push_back(MapObject(MapObject::Exit, c, row, lineNo));
			else if (isMapObjectCell(cell))
			{
				MapObject symbol(MapObject::Symbol, c, row, lineNo);
				symbol.symbol = cell;
				out.objects.push_back(symbol);
			}
			else
				continue;
			line[col] = '.';
		}
		out.rows.push_back(line);
		out.rowLines.push_back(lineNo);
		return ok;
	}

	// Linha da grade v1: só paredes e vazio.
	bool parseRowV1(const std::string& line, int lineNo, MapData& out, std::vector<MapMessage>& messages)
	{
		bool ok = true;
		for (std::size_t col = 0; col < line.size(); ++col)
		{
			char cell = line[col];
			if (isMapWallCell(cell) || cell == '.' || cell == ' ')
				continue;
			std::string where = " (coluna " + toString(static_cast<int>(col) + 1) + ")";
			if (cell >= 'A' && cell <= 'Z')
				addMapError(messages, lineNo, std::string("letra '") + cell + "' na grade" + where
					+ ": no formato v1 spawn, portas, saída, inimigos e itens vão na lista (spawn, door, exit, enemy, item)");
			else
				addMapError(messages, lineNo, std::string("caractere inválido '") + cell + "' na grade" + where);
			ok = false;
		}
		out.rows.push_back(line);
		out.rowLines.push_back(lineNo);
		return ok;
	}
}

bool parseMap(std::istream& in, MapData& out, std::vector<MapMessage>& messages)
{
	out = MapData();
	bool ok = true;
	std::string line;
	int lineNo = 0;
	bool header = true;		// ainda nos comentários do topo
	enum { BeforeGrid, InGrid, AfterGrid } grid = BeforeGrid;	// bloco grid/end do v1
	int gridLine = 0;

	while (std::getline(in, line))
	{
		++lineNo;
		stripCarriageReturn(line);
		if (isComment(line))
		{
			if (header)
				out.headerComments.push_back(line);
			continue;
		}
		if (line.empty())
			continue;
		header = false;

		if (grid == InGrid)
		{
			if (trimmed(line) == "end")
				grid = AfterGrid;
			else if (!parseRowV1(line, lineNo, out, messages))
				ok = false;
			continue;
		}

		if (!looksLikeDirective(line))
		{
			if (out.version >= 1)
			{
				addMapError(messages, lineNo, "linha de grade fora do bloco: no formato v1 a grade fica entre 'grid' e 'end'");
				ok = false;
			}
			else if (!parseRowV0(line, lineNo, out, messages))
				ok = false;
			continue;
		}

		std::string name = directiveName(line);
		std::string args = line.substr(name.size());
		if (name == "version")
		{
			std::istringstream iss(args);
			int version = 0;
			std::string rest;
			if (!out.rows.empty() || grid != BeforeGrid || out.versionLine > 0)
			{
				addMapError(messages, lineNo, "'version' deve aparecer uma vez, antes da grade");
				ok = false;
			}
			else if (!(iss >> version) || (iss >> rest) || version != 1)
			{
				// Versão desconhecida: não dá para saber o que o resto significa; para aqui.
				addMapError(messages, lineNo, "versão '" + trimmed(args) + "' não suportada (este jogo lê a versão 1 e mapas antigos sem 'version')");
				return false;
			}
			else
			{
				out.version = version;
				out.versionLine = lineNo;
			}
			continue;
		}
		if (name == "next")
		{
			if (!parseNext(args, lineNo, out, messages))
				ok = false;
			continue;
		}

		if (out.version == 0)
		{
			// Formato antigo: objetos são letras na grade.
			if (isTextureDirective(name))
			{
				if (!parseTextureDirective(name, name, args, lineNo, out, messages))
					ok = false;
			}
			else if (name == "grid")
			{
				addMapError(messages, lineNo, "'grid' é do formato v1: comece o arquivo com 'version 1'");
				ok = false;
			}
			else
				addMapWarning(messages, lineNo, "linha desconhecida '" + name + "' ignorada");
			continue;
		}

		// Formato v1
		std::vector<std::string> words = tokens(args);
		if (name == "name")
		{
			if (words.empty())
			{
				addMapError(messages, lineNo, "use 'name <nome do mapa>'");
				ok = false;
				continue;
			}
			noteRepeated(messages, lineNo, out.nameLine, "name");
			out.name = trimmed(args);
			out.nameLine = lineNo;
		}
		else if (name == "wall" || name == "floor" || name == "ceiling")
		{
			if (!parseTextureDirective(name, name, args, lineNo, out, messages))
				ok = false;
		}
		else if (name == "door_texture" || name == "locked_texture" || name == "exit_texture")
		{
			if (!parseTextureDirective(name.substr(0, name.find('_')), name, args, lineNo, out, messages))
				ok = false;
		}
		else if ((name == "door" || name == "exit") && words.size() == 1)
		{
			addMapError(messages, lineNo, "no formato v1 a textura é '" + name + "_texture <id>'; '"
				+ objectUsage(name) + "' coloca o objeto");
			ok = false;
		}
		else if (name == "locked")
		{
			addMapError(messages, lineNo, "no formato v1 use 'locked_texture <id>' para a textura e 'door <coluna> <linha> locked' para a porta");
			ok = false;
		}
		else if (isObjectDirective(name))
		{
			if (!parseObject(name, args, lineNo, out, messages))
				ok = false;
		}
		else if (name == "grid")
		{
			if (grid != BeforeGrid)
			{
				addMapError(messages, lineNo, "segunda grade no mapa (só pode haver um bloco 'grid')");
				ok = false;
				continue;
			}
			grid = InGrid;
			gridLine = lineNo;
		}
		else if (name == "end")
		{
			addMapError(messages, lineNo, "'end' sem 'grid' antes");
			ok = false;
		}
		else
			addMapWarning(messages, lineNo, "linha desconhecida '" + name + "' ignorada");
	}

	if (grid == InGrid)
	{
		addMapError(messages, gridLine, "'grid' sem 'end'");
		ok = false;
	}
	if (out.rows.empty())
	{
		addMapError(messages, 0, "mapa sem grade");
		ok = false;
	}
	for (std::size_t i = 0; i < out.objects.size(); ++i)
	{
		if (out.objects[i].kind == MapObject::Spawn)
		{
			out.spawnCol = out.objects[i].col;
			out.spawnRow = out.objects[i].row;
			out.spawnDir = out.objects[i].dir;
			break;
		}
	}
	return ok;
}

bool loadMapFile(const std::string& path, MapData& out, std::vector<MapMessage>& messages)
{
	std::ifstream file(path.c_str());
	if (!file)
	{
		out = MapData();
		addMapError(messages, 0, "não foi possível abrir o arquivo");
		return false;
	}
	bool ok = parseMap(file, out, messages);

	// Caminho de "next" relativo à pasta do mapa atual (caminhos absolutos ficam como estão).
	if (!out.nextMap.empty() && out.nextMap[0] != '/' && out.nextMap[0] != '\\'
		&& !(out.nextMap.size() > 1 && out.nextMap[1] == ':'))
	{
		std::size_t slash = path.find_last_of("/\\");
		if (slash != std::string::npos)
			out.nextMapPath = path.substr(0, slash + 1) + out.nextMap;
	}
	return ok;
}
