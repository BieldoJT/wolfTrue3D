#include "map/map_data.hpp"

MapObject::MapObject()
	: kind(Spawn), col(0), row(0), symbol('\0'), locked(false), hasDir(false), dir(0.0f), line(0)
{}

MapObject::MapObject(Kind kind, int col, int row, int line)
	: kind(kind), col(col), row(row), symbol('\0'), locked(false), hasDir(false), dir(0.0f), line(line)
{}

MapData::MapData()
	: version(0), wallTexture(1), floorTexture(1), ceilingTexture(1),
	doorTexture(0), lockedTexture(0), exitTexture(0),
	wallLine(0), floorLine(0), ceilingLine(0),
	doorLine(0), lockedLine(0), exitLine(0), nextLine(0), versionLine(0), nameLine(0),
	spawnCol(-1), spawnRow(-1), spawnDir(0.0f)
{
	for (int i = 0; i < 9; ++i)
	{
		this->symbolTextures[i] = 0;
		this->symbolLines[i] = 0;
	}
}

bool isMapWallCell(char cell)
{
	return cell == '#' || (cell >= '1' && cell <= '9');
}

bool isMapExitCell(char cell)
{
	return cell == 'X';
}

bool isMapSolidCell(char cell)
{
	return isMapWallCell(cell) || isMapExitCell(cell);
}

bool isMapDoorCell(char cell)
{
	return cell == 'D' || cell == 'L';
}

bool isMapObjectCell(char cell)
{
	return cell >= 'A' && cell <= 'Z' && cell != 'P' && !isMapDoorCell(cell) && !isMapExitCell(cell);
}

bool isMapGridChar(char cell)
{
	return isMapWallCell(cell) || cell == '.' || cell == ' ' || (cell >= 'A' && cell <= 'Z');
}

const MapObject* mapObjectAt(const MapData& map, MapObject::Kind kind, int col, int row)
{
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		const MapObject& object = map.objects[i];
		if (object.kind == kind && object.col == col && object.row == row)
			return &object;
	}
	return 0;
}

char mapCellAt(const MapData& map, int col, int row)
{
	if (row < 0 || row >= static_cast<int>(map.rows.size()))
		return '\0';
	const std::string& cells = map.rows[static_cast<std::size_t>(row)];
	if (col < 0 || col >= static_cast<int>(cells.size()))
		return '\0';
	char cell = cells[static_cast<std::size_t>(col)];
	if (isMapWallCell(cell))
		return cell;
	if (const MapObject* door = mapObjectAt(map, MapObject::Door, col, row))
		return door->locked ? 'L' : 'D';
	if (mapObjectAt(map, MapObject::Exit, col, row))
		return 'X';
	return cell;
}

std::vector<std::string> mapCells(const MapData& map)
{
	std::vector<std::string> cells = map.rows;
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		const MapObject& object = map.objects[i];
		if (object.kind != MapObject::Door && object.kind != MapObject::Exit)
			continue;
		if (object.row < 0 || object.row >= static_cast<int>(cells.size()))
			continue;
		std::string& line = cells[static_cast<std::size_t>(object.row)];
		if (object.col < 0 || object.col >= static_cast<int>(line.size()) || isMapWallCell(line[static_cast<std::size_t>(object.col)]))
			continue;
		line[static_cast<std::size_t>(object.col)] = object.kind == MapObject::Exit ? 'X' : (object.locked ? 'L' : 'D');
	}
	return cells;
}

int mapWallTextureFor(const MapData& map, char cell)
{
	if (cell >= '1' && cell <= '9' && map.symbolTextures[cell - '1'] != 0)
		return map.symbolTextures[cell - '1'];
	if (cell == 'L' && map.lockedTexture != 0)
		return map.lockedTexture;
	if ((cell == 'D' || cell == 'L') && map.doorTexture != 0)
		return map.doorTexture;
	if (cell == 'X' && map.exitTexture != 0)
		return map.exitTexture;
	return map.wallTexture;
}

MapDoorAxis mapDoorAxis(const MapData& map, int col, int row)
{
	if (isMapSolidCell(mapCellAt(map, col - 1, row)) && isMapSolidCell(mapCellAt(map, col + 1, row)))
		return DoorAxisX;
	if (isMapSolidCell(mapCellAt(map, col, row - 1)) && isMapSolidCell(mapCellAt(map, col, row + 1)))
		return DoorAxisZ;
	return DoorAxisNone;
}
