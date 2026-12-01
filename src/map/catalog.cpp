#include "map/catalog.hpp"
#include "map/map_data.hpp"

#include <cctype>
#include <fstream>
#include <sstream>

namespace
{
	const std::size_t MAX_RECOIL_POINTS = 60;
	const float MAX_RECOIL_DEGREES = 45.0f;

	// Lê "x,y" (graus). Devolve false se não for exatamente dois números separados por vírgula.
	bool readRecoilPoint(const std::string& text, std::pair<float, float>& out)
	{
		std::size_t comma = text.find(',');
		if (comma == std::string::npos || comma == 0 || comma + 1 >= text.size())
			return false;
		std::istringstream xs(text.substr(0, comma));
		std::istringstream ys(text.substr(comma + 1));
		std::string rest;
		if (!(xs >> out.first) || (xs >> rest) || !(ys >> out.second) || (ys >> rest))
			return false;
		return true;
	}

	void trim(std::string& text)
	{
		while (!text.empty() && std::isspace(static_cast<unsigned char>(text[text.size() - 1])))
			text.erase(text.size() - 1);
		std::size_t start = 0;
		while (start < text.size() && std::isspace(static_cast<unsigned char>(text[start])))
			++start;
		if (start > 0)
			text.erase(0, start);
	}
}

bool readTextureCatalog(const std::string& path, std::map<int, std::string>& out, std::vector<MapMessage>& messages)
{
	out.clear();
	std::ifstream file(path.c_str());
	if (!file)
	{
		addMapError(messages, 0, "não foi possível abrir o catálogo de texturas");
		return false;
	}

	bool ok = true;
	std::string line;
	int lineNo = 0;
	while (std::getline(file, line))
	{
		++lineNo;
		trim(line);
		if (line.empty() || line[0] == '#')
			continue;
		if (line.size() >= 2 && line[0] == '/' && line[1] == '/')
			continue;

		std::istringstream iss(line);
		int textureId = 0;
		if (!(iss >> textureId) || textureId <= 0)
		{
			addMapError(messages, lineNo, "id de textura inválido (use 'id caminho', id inteiro maior que zero)");
			ok = false;
			continue;
		}

		std::string imagePath;
		std::getline(iss, imagePath);
		trim(imagePath);
		if (imagePath.empty())
		{
			addMapError(messages, lineNo, "caminho vazio para a textura");
			ok = false;
			continue;
		}
		if (out.find(textureId) != out.end())
		{
			std::ostringstream oss;
			oss << "id de textura repetido: " << textureId;
			addMapError(messages, lineNo, oss.str());
			ok = false;
			continue;
		}
		out[textureId] = imagePath;
	}

	if (out.empty() && ok)
	{
		addMapError(messages, 0, "catálogo de texturas vazio");
		ok = false;
	}
	return ok;
}

std::set<int> catalogIds(const std::map<int, std::string>& catalog)
{
	std::set<int> ids;
	for (std::map<int, std::string>::const_iterator it = catalog.begin(); it != catalog.end(); ++it)
		ids.insert(it->first);
	return ids;
}

ItemDef::ItemDef()
	: symbol('\0'), textureId(0), effect(Ammo), amount(0)
{}

namespace
{
	bool readEffect(const std::string& text, ItemDef::Effect& out)
	{
		if (text == "ammo")
			out = ItemDef::Ammo;
		else if (text == "health")
			out = ItemDef::Health;
		else if (text == "key")
			out = ItemDef::Key;
		else if (text == "weapon")
			out = ItemDef::Weapon;
		else
			return false;
		return true;
	}
}

bool readItemCatalog(const std::string& path, std::map<char, ItemDef>& out, std::vector<MapMessage>& messages)
{
	out.clear();
	std::ifstream file(path.c_str());
	if (!file)
	{
		addMapError(messages, 0, "não foi possível abrir o catálogo de itens");
		return false;
	}

	bool ok = true;
	std::string line;
	int lineNo = 0;
	while (std::getline(file, line))
	{
		++lineNo;
		trim(line);
		if (line.empty() || (line.size() >= 2 && line[0] == '/' && line[1] == '/'))
			continue;

		std::istringstream iss(line);
		std::string symbol;
		std::string effect;
		ItemDef item;
		if (!(iss >> symbol >> item.name >> item.textureId >> effect >> item.amount))
		{
			addMapError(messages, lineNo, "use 'símbolo nome textura efeito quantidade'");
			ok = false;
			continue;
		}
		if (symbol.size() != 1 || !isMapObjectCell(symbol[0]))
		{
			addMapError(messages, lineNo, "símbolo de item deve ser uma letra maiúscula (exceto P, D, L e X)");
			ok = false;
			continue;
		}
		if (!readEffect(effect, item.effect))
		{
			addMapError(messages, lineNo, "efeito '" + effect + "' desconhecido (use ammo, health, key ou weapon)");
			ok = false;
			continue;
		}
		if (item.textureId <= 0 || item.amount <= 0)
		{
			addMapError(messages, lineNo, "textura e quantidade devem ser inteiros maiores que zero");
			ok = false;
			continue;
		}
		item.symbol = symbol[0];
		if (out.find(item.symbol) != out.end())
		{
			addMapError(messages, lineNo, "símbolo de item repetido: " + symbol);
			ok = false;
			continue;
		}
		if (findItemByName(out, item.name))
		{
			// Mapas v1 citam o item pelo nome.
			addMapError(messages, lineNo, "nome de item repetido: " + item.name);
			ok = false;
			continue;
		}
		out[item.symbol] = item;
	}
	return ok;
}

WeaponDef::WeaponDef()
	: slot(0), textureId(0), damageMin(0), damageMax(0), fireRate(1.0f),
	  magazine(1), reloadTime(1.0f), range(1.0f), automatic(false), spreadStill(0.5f), spreadMoving(4.0f),
	  spreadPerShot(1.0f), spreadMaxShots(4.0f), spreadRecovery(6.0f), recoilRecovery(0.0f)
{}

EnemyDef::EnemyDef()
	: symbol('\0'), textureId(0), health(1), speed(1.0f), damageMin(0), damageMax(0),
	  fireRate(1.0f), range(1.0f), sight(1.0f), accuracy(0.5f), drop('\0'),
	  height(1.0f), width(1.0f), directions(1), deathFrames(1), corpseFrames(0)
{}

namespace
{
	bool isComment(const std::string& line)
	{
		return line.empty() || (line.size() >= 2 && line[0] == '/' && line[1] == '/');
	}

	std::string toText(int value)
	{
		std::ostringstream oss;
		oss << value;
		return oss.str();
	}
}

bool readWeaponCatalog(const std::string& path, std::map<int, WeaponDef>& out, std::vector<MapMessage>& messages)
{
	out.clear();
	std::ifstream file(path.c_str());
	if (!file)
	{
		addMapError(messages, 0, "não foi possível abrir o catálogo de armas");
		return false;
	}

	bool ok = true;
	std::string line;
	int lineNo = 0;
	// Linhas "recuo" podem vir antes ou depois da arma: aplicadas no fim.
	struct RecoilLine
	{
		int lineNo;
		int slot;
		float recovery;
		std::vector<std::pair<float, float> > points;
	};
	std::vector<RecoilLine> recoils;
	while (std::getline(file, line))
	{
		++lineNo;
		trim(line);
		if (isComment(line))
			continue;

		std::istringstream iss(line);
		if (line.compare(0, 6, "recuo ") == 0)
		{
			std::string tag;
			RecoilLine recoil;
			recoil.lineNo = lineNo;
			if (!(iss >> tag >> recoil.slot >> recoil.recovery))
			{
				addMapError(messages, lineNo, "use 'recuo slot recuperação x,y x,y ...' (graus/s e graus por tiro)");
				ok = false;
				continue;
			}
			bool valid = true;
			std::string token;
			while (iss >> token)
			{
				std::pair<float, float> point;
				if (!readRecoilPoint(token, point))
				{
					addMapError(messages, lineNo, "ponto de recuo '" + token + "' inválido (use x,y em graus, ex.: 0.2,1.5)");
					valid = false;
					break;
				}
				if (point.first < -MAX_RECOIL_DEGREES || point.first > MAX_RECOIL_DEGREES
					|| point.second < -MAX_RECOIL_DEGREES || point.second > MAX_RECOIL_DEGREES)
				{
					addMapError(messages, lineNo, "ponto de recuo '" + token + "' fora de -45 a 45 graus");
					valid = false;
					break;
				}
				recoil.points.push_back(point);
			}
			if (valid && recoil.recovery <= 0.0f)
			{
				addMapError(messages, lineNo, "recuperação do recuo deve ser > 0 (graus/s)");
				valid = false;
			}
			if (valid && recoil.points.empty())
			{
				addMapError(messages, lineNo, "recuo sem pontos: use 'recuo slot recuperação x,y x,y ...'");
				valid = false;
			}
			if (valid && recoil.points.size() > MAX_RECOIL_POINTS)
			{
				addMapError(messages, lineNo, "recuo com mais de " + toText(static_cast<int>(MAX_RECOIL_POINTS)) + " pontos");
				valid = false;
			}
			if (!valid)
			{
				ok = false;
				continue;
			}
			recoils.push_back(recoil);
			continue;
		}

		WeaponDef weapon;
		std::string mode;
		if (!(iss >> weapon.slot >> weapon.name >> weapon.textureId >> weapon.damageMin >> weapon.damageMax
			>> weapon.fireRate >> weapon.magazine >> weapon.reloadTime >> weapon.range >> mode))
		{
			addMapError(messages, lineNo, "use 'slot nome textura dano_min dano_max cadência pente recarga alcance modo [dispersão_parado dispersão_andando [dispersão_por_tiro dispersão_máxima recuperação]]'");
			ok = false;
			continue;
		}
		if (weapon.slot < 1 || weapon.slot > 9)
		{
			addMapError(messages, lineNo, "slot da arma deve ser de 1 a 9");
			ok = false;
			continue;
		}
		if (mode != "semi" && mode != "auto")
		{
			addMapError(messages, lineNo, "modo '" + mode + "' desconhecido (use semi ou auto)");
			ok = false;
			continue;
		}
		weapon.automatic = mode == "auto";
		// Campos opcionais: dispersão parado e andando (graus).
		float still = 0.0f;
		float moving = 0.0f;
		if (iss >> still)
		{
			if (!(iss >> moving) || still < 0.0f || moving < still || moving > 45.0f)
			{
				addMapError(messages, lineNo, "dispersão inválida: use 'dispersão_parado dispersão_andando' em graus, andando >= parado");
				ok = false;
				continue;
			}
			weapon.spreadStill = still;
			weapon.spreadMoving = moving;

			// Mais opcionais: dispersão por tiro seguido, teto e recuperação.
			float perShot = 0.0f;
			if (iss >> perShot)
			{
				float maxShots = 0.0f;
				float recovery = 0.0f;
				if (!(iss >> maxShots >> recovery) || perShot < 0.0f || maxShots < 0.0f || maxShots > 45.0f
					|| recovery <= 0.0f)
				{
					addMapError(messages, lineNo, "dispersão por tiro inválida: use 'dispersão_por_tiro dispersão_máxima recuperação' (graus, graus, graus/s > 0)");
					ok = false;
					continue;
				}
				weapon.spreadPerShot = perShot;
				weapon.spreadMaxShots = maxShots;
				weapon.spreadRecovery = recovery;
			}
		}
		if (weapon.textureId <= 0 || weapon.damageMin < 0 || weapon.damageMax < weapon.damageMin
			|| weapon.fireRate <= 0.0f || weapon.magazine <= 0 || weapon.reloadTime < 0.0f || weapon.range <= 0.0f)
		{
			addMapError(messages, lineNo, "valores inválidos (textura > 0, dano_max >= dano_min >= 0, cadência, pente e alcance > 0)");
			ok = false;
			continue;
		}
		if (out.find(weapon.slot) != out.end())
		{
			addMapError(messages, lineNo, "slot de arma repetido: " + toText(weapon.slot));
			ok = false;
			continue;
		}
		out[weapon.slot] = weapon;
	}
	std::set<int> withRecoil;
	for (std::size_t i = 0; i < recoils.size(); ++i)
	{
		const RecoilLine& recoil = recoils[i];
		std::map<int, WeaponDef>::iterator weapon = out.find(recoil.slot);
		if (weapon == out.end())
		{
			addMapError(messages, recoil.lineNo, "recuo para o slot " + toText(recoil.slot) + ", que não tem arma");
			ok = false;
			continue;
		}
		if (!withRecoil.insert(recoil.slot).second)
		{
			addMapError(messages, recoil.lineNo, "recuo repetido para o slot " + toText(recoil.slot));
			ok = false;
			continue;
		}
		weapon->second.recoilPattern = recoil.points;
		weapon->second.recoilRecovery = recoil.recovery;
	}
	if (out.empty() && ok)
	{
		addMapError(messages, 0, "catálogo de armas vazio (o jogador precisa de pelo menos uma arma)");
		ok = false;
	}
	return ok;
}

bool readEnemyCatalog(const std::string& path, std::map<char, EnemyDef>& out, std::vector<MapMessage>& messages)
{
	out.clear();
	std::ifstream file(path.c_str());
	if (!file)
	{
		addMapError(messages, 0, "não foi possível abrir o catálogo de inimigos");
		return false;
	}

	bool ok = true;
	std::string line;
	int lineNo = 0;
	// Linhas "animacao" podem vir antes ou depois do inimigo: aplicadas no fim.
	struct Animation
	{
		int line;
		std::string name;
		int directions;
		int death;
		int corpse;
	};
	std::vector<Animation> animations;
	while (std::getline(file, line))
	{
		++lineNo;
		trim(line);
		if (isComment(line))
			continue;

		if (line.compare(0, 9, "animacao ") == 0)
		{
			std::istringstream anim(line.substr(9));
			Animation a = {lineNo, "", 0, 0, 0};
			std::string extra;
			if (!(anim >> a.name >> a.directions >> a.death >> a.corpse) || (anim >> extra))
			{
				addMapError(messages, lineNo, "use 'animacao nome direções morte corpo' (ex.: animacao soldado 8 6 6)");
				ok = false;
				continue;
			}
			if (a.directions != 1 && a.directions != 8)
			{
				addMapError(messages, lineNo, "direções da animação devem ser 1 ou 8");
				ok = false;
				continue;
			}
			if (a.death < 1 || a.death > 30 || a.corpse < 0 || a.corpse > 30)
			{
				addMapError(messages, lineNo, "quadros de morte de 1 a 30 e quadros do corpo de 0 a 30");
				ok = false;
				continue;
			}
			animations.push_back(a);
			continue;
		}

		std::istringstream iss(line);
		EnemyDef enemy;
		std::string symbol;
		std::string drop;
		if (!(iss >> symbol >> enemy.name >> enemy.textureId >> enemy.health >> enemy.speed >> enemy.damageMin
			>> enemy.damageMax >> enemy.fireRate >> enemy.range >> enemy.sight >> enemy.accuracy >> drop))
		{
			addMapError(messages, lineNo,
				"use 'símbolo nome textura vida velocidade dano_min dano_max cadência alcance visão precisão drop [altura largura]'");
			ok = false;
			continue;
		}
		if (symbol.size() != 1 || !isMapObjectCell(symbol[0]))
		{
			addMapError(messages, lineNo, "símbolo de inimigo deve ser uma letra maiúscula (exceto P, D, L e X)");
			ok = false;
			continue;
		}
		if (drop != "-" && (drop.size() != 1 || !isMapObjectCell(drop[0])))
		{
			addMapError(messages, lineNo, "drop deve ser a letra de um item ou '-'");
			ok = false;
			continue;
		}
		if (enemy.textureId <= 0 || enemy.health <= 0 || enemy.speed < 0.0f || enemy.damageMin < 0
			|| enemy.damageMax < enemy.damageMin || enemy.fireRate <= 0.0f || enemy.range <= 0.0f
			|| enemy.sight <= 0.0f || enemy.accuracy < 0.0f || enemy.accuracy > 1.0f)
		{
			addMapError(messages, lineNo, "valores inválidos (vida, textura, cadência, alcance e visão > 0; precisão de 0 a 1)");
			ok = false;
			continue;
		}
		enemy.symbol = symbol[0];
		enemy.drop = drop == "-" ? '\0' : drop[0];
		// Opcionais: altura e largura (inimigos menores ou maiores).
		float height = 0.0f;
		if (iss >> height)
		{
			float width = 0.0f;
			if (!(iss >> width) || height <= 0.0f || width <= 0.0f || height > 3.0f || width > 3.0f)
			{
				addMapError(messages, lineNo, "tamanho inválido: use 'altura largura' (maiores que 0, até 3)");
				ok = false;
				continue;
			}
			if (height > 1.0f)
				addMapWarning(messages, lineNo, "altura maior que 1 atravessa o teto (as salas têm 1 célula de altura)");
			enemy.height = height;
			enemy.width = width;
		}
		if (out.find(enemy.symbol) != out.end())
		{
			addMapError(messages, lineNo, "símbolo de inimigo repetido: " + symbol);
			ok = false;
			continue;
		}
		if (findEnemyByName(out, enemy.name))
		{
			// Mapas v1 citam o inimigo pelo nome.
			addMapError(messages, lineNo, "nome de inimigo repetido: " + enemy.name);
			ok = false;
			continue;
		}
		out[enemy.symbol] = enemy;
	}

	std::set<std::string> animated;
	for (std::size_t i = 0; i < animations.size(); ++i)
	{
		const Animation& a = animations[i];
		EnemyDef* target = 0;
		for (std::map<char, EnemyDef>::iterator it = out.begin(); it != out.end(); ++it)
			if (it->second.name == a.name)
				target = &it->second;
		if (!target)
		{
			addMapError(messages, a.line, "animacao de inimigo que não existe: " + a.name);
			ok = false;
			continue;
		}
		if (!animated.insert(a.name).second)
		{
			addMapError(messages, a.line, "animacao repetida para " + a.name);
			ok = false;
			continue;
		}
		target->directions = a.directions;
		target->deathFrames = a.death;
		target->corpseFrames = a.corpse;
	}
	return ok;
}

bool checkCatalogSymbols(const std::map<char, ItemDef>& items, const std::map<char, EnemyDef>& enemies,
	std::vector<MapMessage>& messages)
{
	bool ok = true;
	for (std::map<char, EnemyDef>::const_iterator it = enemies.begin(); it != enemies.end(); ++it)
	{
		if (items.find(it->first) != items.end())
		{
			addMapError(messages, 0, std::string("símbolo '") + it->first + "' está em items.txt e em enemies.txt");
			ok = false;
		}
		if (it->second.drop != '\0' && items.find(it->second.drop) == items.end())
			addMapWarning(messages, 0, "drop '" + std::string(1, it->second.drop) + "' do inimigo '"
				+ it->second.name + "' não existe em items.txt");
	}
	return ok;
}

const ItemDef* findItemByName(const std::map<char, ItemDef>& items, const std::string& name)
{
	for (std::map<char, ItemDef>::const_iterator it = items.begin(); it != items.end(); ++it)
		if (it->second.name == name)
			return &it->second;
	return 0;
}

const EnemyDef* findEnemyByName(const std::map<char, EnemyDef>& enemies, const std::string& name)
{
	for (std::map<char, EnemyDef>::const_iterator it = enemies.begin(); it != enemies.end(); ++it)
		if (it->second.name == name)
			return &it->second;
	return 0;
}

namespace
{
	struct SoundEventInfo
	{
		const char* name;
		SoundTarget target;
	};

	const SoundEventInfo SOUND_EVENTS[] = {
		{"tiro", SoundWeaponName},
		{"recarga", SoundWeaponName},
		{"troca", SoundWeaponName},
		{"sem_municao", SoundWeaponName},
		{"inimigo_alerta", SoundEnemyName},
		{"inimigo_tiro", SoundEnemyName},
		{"inimigo_dor", SoundEnemyName},
		{"inimigo_morte", SoundEnemyName},
		{"item", SoundItemName},
		{"porta_abre", SoundNoName},
		{"porta_fecha", SoundNoName},
		{"porta_trancada", SoundNoName},
		{"porta_destranca", SoundNoName},
		{"jogador_dor", SoundNoName},
		{"jogador_morte", SoundNoName},
		{"saida", SoundNoName}
	};

	bool weaponNamed(const std::map<int, WeaponDef>& weapons, const std::string& name)
	{
		for (std::map<int, WeaponDef>::const_iterator it = weapons.begin(); it != weapons.end(); ++it)
			if (it->second.name == name)
				return true;
		return false;
	}
}

bool soundEventTarget(const std::string& event, SoundTarget& target)
{
	for (std::size_t i = 0; i < sizeof(SOUND_EVENTS) / sizeof(SOUND_EVENTS[0]); ++i)
		if (event == SOUND_EVENTS[i].name)
		{
			target = SOUND_EVENTS[i].target;
			return true;
		}
	return false;
}

bool readSoundCatalog(const std::string& path, std::map<std::string, std::string>& out, std::vector<MapMessage>& messages,
	const std::map<char, ItemDef>* items, const std::map<char, EnemyDef>* enemies, const std::map<int, WeaponDef>* weapons)
{
	out.clear();
	std::ifstream file(path.c_str());
	if (!file)
	{
		addMapError(messages, 0, "não foi possível abrir o catálogo de sons");
		return false;
	}

	bool ok = true;
	std::string line;
	int lineNo = 0;
	while (std::getline(file, line))
	{
		++lineNo;
		trim(line);
		if (line.empty() || line[0] == '#' || (line.size() >= 2 && line[0] == '/' && line[1] == '/'))
			continue;

		std::istringstream iss(line);
		std::vector<std::string> words;
		std::string word;
		while (iss >> word)
			words.push_back(word);
		if (words.size() != 2 && words.size() != 3)
		{
			addMapError(messages, lineNo, "linha de som inválida (use 'evento arquivo' ou 'evento nome arquivo', sem espaços no caminho)");
			ok = false;
			continue;
		}
		const std::string& event = words[0];
		std::string name = words.size() == 3 ? words[1] : std::string();
		const std::string& soundPath = words.back();
		std::string key = name.empty() ? event : event + " " + name;
		if (out.find(key) != out.end())
		{
			addMapError(messages, lineNo, "som repetido para '" + key + "'");
			ok = false;
			continue;
		}

		SoundTarget target = SoundNoName;
		if (!soundEventTarget(event, target))
			addMapWarning(messages, lineNo, "evento de som desconhecido '" + event + "' (veja a lista em docs/05-assets.md)");
		else if (!name.empty())
		{
			if (target == SoundNoName)
				addMapWarning(messages, lineNo, "o evento '" + event + "' não aceita nome (vale para todos)");
			else if (target == SoundWeaponName && weapons && !weaponNamed(*weapons, name))
				addMapWarning(messages, lineNo, "arma '" + name + "' não existe no catálogo de armas");
			else if (target == SoundEnemyName && enemies && !findEnemyByName(*enemies, name))
				addMapWarning(messages, lineNo, "inimigo '" + name + "' não existe no catálogo de inimigos");
			else if (target == SoundItemName && items && !findItemByName(*items, name))
				addMapWarning(messages, lineNo, "item '" + name + "' não existe no catálogo de itens");
		}
		if (!std::ifstream(soundPath.c_str()))
			addMapWarning(messages, lineNo, "arquivo de som não encontrado: " + soundPath);
		out[key] = soundPath;
	}
	return ok;
}
