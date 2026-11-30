#include "map/map_writer.hpp"

#include <sstream>

namespace
{
	// Número sem zeros sobrando: 90 -> "90", 22.5 -> "22.5".
	std::string number(float value)
	{
		std::ostringstream oss;
		oss.precision(6);
		oss << value;
		return oss.str();
	}

	void writeObjects(const MapData& map, MapObject::Kind kind, std::ostream& out)
	{
		for (std::size_t i = 0; i < map.objects.size(); ++i)
		{
			const MapObject& object = map.objects[i];
			if (object.kind != kind)
				continue;
			switch (kind)
			{
				case MapObject::Spawn: out << "spawn"; break;
				case MapObject::Door: out << "door"; break;
				case MapObject::Exit: out << "exit"; break;
				case MapObject::Enemy: out << "enemy " << object.name; break;
				case MapObject::Item: out << "item " << object.name; break;
				default: continue;
			}
			out << " " << object.col << " " << object.row;
			if (kind == MapObject::Door && object.locked)
				out << " locked";
			if ((kind == MapObject::Spawn || kind == MapObject::Enemy) && object.hasDir)
				out << " dir=" << number(object.dir);
			out << "\n";
		}
	}
}

bool writeMap(const MapData& map, std::ostream& out, std::vector<MapMessage>& messages)
{
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		if (map.objects[i].kind == MapObject::Symbol)
		{
			addMapError(messages, map.objects[i].line, std::string("letra '") + map.objects[i].symbol
				+ "' sem item ou inimigo nos catálogos: não dá para gravar em v1 (passe --items e --enemies)");
			return false;
		}
	}

	for (std::size_t i = 0; i < map.headerComments.size(); ++i)
		out << map.headerComments[i] << "\n";
	out << "version 1\n";
	if (!map.name.empty())
		out << "name " << map.name << "\n";
	if (!map.nextMap.empty())
		out << "next " << map.nextMap << "\n";
	if (map.wallLine > 0)
		out << "wall " << map.wallTexture << "\n";
	for (int i = 0; i < 9; ++i)
		if (map.symbolLines[i] > 0)
			out << "wall " << (i + 1) << " " << map.symbolTextures[i] << "\n";
	if (map.floorLine > 0)
		out << "floor " << map.floorTexture << "\n";
	if (map.ceilingLine > 0)
		out << "ceiling " << map.ceilingTexture << "\n";
	if (map.doorLine > 0)
		out << "door_texture " << map.doorTexture << "\n";
	if (map.lockedLine > 0)
		out << "locked_texture " << map.lockedTexture << "\n";
	if (map.exitLine > 0)
		out << "exit_texture " << map.exitTexture << "\n";

	out << "\ngrid\n";
	for (std::size_t i = 0; i < map.rows.size(); ++i)
		out << map.rows[i] << "\n";
	out << "end\n";

	if (!map.objects.empty())
		out << "\n";
	writeObjects(map, MapObject::Spawn, out);
	writeObjects(map, MapObject::Door, out);
	writeObjects(map, MapObject::Exit, out);
	writeObjects(map, MapObject::Enemy, out);
	writeObjects(map, MapObject::Item, out);
	return static_cast<bool>(out);
}
