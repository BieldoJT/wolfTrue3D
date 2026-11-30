#include "editor/editor_document.hpp"

#include <utility>
#include <vector>

namespace
{
	bool isStructure(char cell)
	{
		return isMapWallCell(cell) || cell == '.';
	}
}

EditorDocument::EditorDocument()
	: dirty(false), pendingSnapshot(false)
{
	this->newMap(16, 12);
}

void EditorDocument::newMap(int width, int height)
{
	if (width < 3)
		width = 3;
	if (height < 3)
		height = 3;
	MapData map;
	map.version = 1;
	map.wallLine = 1;	// grava "wall 1": o mapa novo já diz a textura de '#'
	for (int row = 0; row < height; ++row)
	{
		bool edge = row == 0 || row == height - 1;
		std::string line(static_cast<std::size_t>(width), edge ? '#' : '.');
		line[0] = '#';
		line[static_cast<std::size_t>(width - 1)] = '#';
		map.rows.push_back(line);
		map.rowLines.push_back(0);
	}
	map.objects.push_back(MapObject(MapObject::Spawn, 1, 1, 0));
	this->load(map, "");
}

void EditorDocument::load(const MapData& map, const std::string& path)
{
	this->current = map;
	this->current.version = 1;	// o editor sempre grava em v1
	this->filePath = path;
	this->undoStack.clear();
	this->redoStack.clear();
	this->dirty = false;
	this->pendingSnapshot = false;
	this->syncSpawn();
}

const MapData& EditorDocument::map() const
{
	return this->current;
}

const std::string& EditorDocument::path() const
{
	return this->filePath;
}

void EditorDocument::setPath(const std::string& path)
{
	this->filePath = path;
}

bool EditorDocument::modified() const
{
	return this->dirty;
}

void EditorDocument::markSaved()
{
	this->dirty = false;
}

int EditorDocument::width() const
{
	std::size_t width = 0;
	for (std::size_t i = 0; i < this->current.rows.size(); ++i)
		if (this->current.rows[i].size() > width)
			width = this->current.rows[i].size();
	return static_cast<int>(width);
}

int EditorDocument::height() const
{
	return static_cast<int>(this->current.rows.size());
}

bool EditorDocument::inside(int col, int row) const
{
	return row >= 0 && row < this->height() && col >= 0
		&& col < static_cast<int>(this->current.rows[static_cast<std::size_t>(row)].size());
}

char EditorDocument::cellAt(int col, int row) const
{
	if (!this->inside(col, row))
		return '\0';
	return this->current.rows[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
}

int EditorDocument::objectIndex(int col, int row) const
{
	for (std::size_t i = 0; i < this->current.objects.size(); ++i)
		if (this->current.objects[i].col == col && this->current.objects[i].row == row)
			return static_cast<int>(i);
	return -1;
}

const MapObject* EditorDocument::objectAt(int col, int row) const
{
	int index = this->objectIndex(col, row);
	return index >= 0 ? &this->current.objects[static_cast<std::size_t>(index)] : 0;
}

void EditorDocument::dropUnusedSnapshot()
{
	if (this->pendingSnapshot && !this->undoStack.empty())
		this->undoStack.pop_back();
	this->pendingSnapshot = false;
}

void EditorDocument::begin()
{
	this->dropUnusedSnapshot();
	this->undoStack.push_back(this->current);
	while (this->undoStack.size() > MAX_UNDO)
		this->undoStack.pop_front();
	this->pendingSnapshot = true;
}

void EditorDocument::touched()
{
	this->dirty = true;
	if (this->pendingSnapshot)
	{
		// A foto de begin() vale: houve mudança. Refazer deixa de fazer sentido.
		this->pendingSnapshot = false;
		this->redoStack.clear();
	}
}

bool EditorDocument::undo()
{
	this->dropUnusedSnapshot();
	if (this->undoStack.empty())
		return false;
	this->redoStack.push_back(this->current);
	this->current = this->undoStack.back();
	this->undoStack.pop_back();
	this->dirty = true;
	return true;
}

bool EditorDocument::redo()
{
	this->dropUnusedSnapshot();
	if (this->redoStack.empty())
		return false;
	this->undoStack.push_back(this->current);
	this->current = this->redoStack.back();
	this->redoStack.pop_back();
	this->dirty = true;
	return true;
}

bool EditorDocument::canUndo() const
{
	return this->undoStack.size() > (this->pendingSnapshot ? 1u : 0u);
}

bool EditorDocument::canRedo() const
{
	return !this->redoStack.empty();
}

void EditorDocument::syncSpawn()
{
	MapData& map = this->current;
	map.spawnCol = -1;
	map.spawnRow = -1;
	map.spawnDir = 0.0f;
	for (std::size_t i = 0; i < map.objects.size(); ++i)
	{
		if (map.objects[i].kind == MapObject::Spawn)
		{
			map.spawnCol = map.objects[i].col;
			map.spawnRow = map.objects[i].row;
			map.spawnDir = map.objects[i].dir;
			return;
		}
	}
}

bool EditorDocument::setCell(int col, int row, char cell)
{
	if (!this->inside(col, row) || !isStructure(cell))
		return false;
	char& target = this->current.rows[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
	int index = this->objectIndex(col, row);
	bool changed = target != cell;
	// Parede apaga o objeto da célula; vazio mantém (pintar vazio sobre um objeto não o apaga).
	if (index >= 0 && isMapWallCell(cell))
	{
		this->current.objects.erase(this->current.objects.begin() + index);
		changed = true;
	}
	target = cell;
	if (changed)
	{
		this->syncSpawn();
		this->touched();
	}
	return changed;
}

bool EditorDocument::placeObject(const MapObject& object)
{
	if (!this->inside(object.col, object.row) || object.kind == MapObject::Symbol)
		return false;
	MapObject placed = object;
	placed.line = 0;
	int index = this->objectIndex(object.col, object.row);
	if (index >= 0)
	{
		const MapObject& old = this->current.objects[static_cast<std::size_t>(index)];
		if (old.kind == placed.kind && old.name == placed.name && old.locked == placed.locked
			&& old.hasDir == placed.hasDir && old.dir == placed.dir)
			return false;
		this->current.objects.erase(this->current.objects.begin() + index);
	}
	if (placed.kind == MapObject::Spawn)
	{
		// Só um spawn: pintar outro move o spawn.
		for (std::size_t i = 0; i < this->current.objects.size(); ++i)
		{
			if (this->current.objects[i].kind == MapObject::Spawn)
			{
				this->current.objects.erase(this->current.objects.begin() + static_cast<long>(i));
				break;
			}
		}
	}
	char& cell = this->current.rows[static_cast<std::size_t>(placed.row)][static_cast<std::size_t>(placed.col)];
	if (isMapWallCell(cell))
		cell = '.';
	this->current.objects.push_back(placed);
	this->syncSpawn();
	this->touched();
	return true;
}

bool EditorDocument::removeAt(int col, int row)
{
	int index = this->objectIndex(col, row);
	if (index >= 0)
	{
		this->current.objects.erase(this->current.objects.begin() + index);
		this->syncSpawn();
		this->touched();
		return true;
	}
	return this->setCell(col, row, '.');
}

bool EditorDocument::rotateAt(int col, int row)
{
	int index = this->objectIndex(col, row);
	if (index < 0)
		return false;
	MapObject& object = this->current.objects[static_cast<std::size_t>(index)];
	if (object.kind != MapObject::Spawn && object.kind != MapObject::Enemy)
		return false;
	float dir = object.hasDir ? object.dir + 90.0f : 90.0f;
	while (dir >= 360.0f)
		dir -= 360.0f;
	object.dir = dir;
	object.hasDir = true;
	this->syncSpawn();
	this->touched();
	return true;
}

bool EditorDocument::fillRect(int col0, int row0, int col1, int row1, char cell)
{
	if (col0 > col1)
		std::swap(col0, col1);
	if (row0 > row1)
		std::swap(row0, row1);
	bool changed = false;
	for (int row = row0; row <= row1; ++row)
		for (int col = col0; col <= col1; ++col)
			changed = this->setCell(col, row, cell) || changed;
	return changed;
}

bool EditorDocument::fillRectObject(int col0, int row0, int col1, int row1, const MapObject& object)
{
	if (col0 > col1)
		std::swap(col0, col1);
	if (row0 > row1)
		std::swap(row0, row1);
	bool changed = false;
	for (int row = row0; row <= row1; ++row)
	{
		for (int col = col0; col <= col1; ++col)
		{
			MapObject placed = object;
			placed.col = col;
			placed.row = row;
			changed = this->placeObject(placed) || changed;
		}
	}
	return changed;
}

bool EditorDocument::floodFill(int col, int row, char cell)
{
	if (!this->inside(col, row) || !isStructure(cell))
		return false;
	char from = this->cellAt(col, row);
	// Vazio conta '.' e espaço como a mesma região.
	bool fromEmpty = from == '.' || from == ' ';
	if (from == cell)
		return false;
	std::vector<std::pair<int, int> > stack;
	std::vector<std::vector<bool> > seen(static_cast<std::size_t>(this->height()));
	for (int r = 0; r < this->height(); ++r)
		seen[static_cast<std::size_t>(r)].assign(this->current.rows[static_cast<std::size_t>(r)].size(), false);
	stack.push_back(std::make_pair(col, row));
	bool changed = false;
	while (!stack.empty())
	{
		int c = stack.back().first;
		int r = stack.back().second;
		stack.pop_back();
		if (!this->inside(c, r) || seen[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)])
			continue;
		char here = this->cellAt(c, r);
		bool same = fromEmpty ? (here == '.' || here == ' ') : here == from;
		if (!same)
			continue;
		seen[static_cast<std::size_t>(r)][static_cast<std::size_t>(c)] = true;
		changed = this->setCell(c, r, cell) || changed;
		stack.push_back(std::make_pair(c + 1, r));
		stack.push_back(std::make_pair(c - 1, r));
		stack.push_back(std::make_pair(c, r + 1));
		stack.push_back(std::make_pair(c, r - 1));
	}
	return changed;
}

bool EditorDocument::resize(int width, int height)
{
	if (width < 3 || height < 3 || width > 200 || height > 200)
		return false;
	if (width == this->width() && height == this->height())
		return false;
	MapData& map = this->current;
	std::vector<std::string> rows;
	for (int row = 0; row < height; ++row)
	{
		std::string line = row < this->height() ? map.rows[static_cast<std::size_t>(row)] : std::string();
		line.resize(static_cast<std::size_t>(width), '#');
		rows.push_back(line);
	}
	map.rows = rows;
	map.rowLines.assign(rows.size(), 0);
	std::vector<MapObject> kept;
	for (std::size_t i = 0; i < map.objects.size(); ++i)
		if (map.objects[i].col < width && map.objects[i].row < height)
			kept.push_back(map.objects[i]);
	map.objects = kept;
	this->syncSpawn();
	this->touched();
	return true;
}

MapData& EditorDocument::edit()
{
	this->touched();
	return this->current;
}
