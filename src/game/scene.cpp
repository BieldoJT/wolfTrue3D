#include "game/scene.hpp"

Scene::Scene()
	: nextId(0), player(NO_ENTITY), time(0.0f), sessionSeed(0)
{
	Mesh::uploadUnitCube(this->cube);
	Mesh::uploadQuad(this->quad);
}

EntityId Scene::createEntity()
{
	return this->nextId++;
}

void Scene::destroyEntity(EntityId id)
{
	this->transforms.remove(id);
	this->cameras.remove(id);
	this->meshRenderers.remove(id);
	this->colliders.remove(id);
	this->doors.remove(id);
	this->pickups.remove(id);
	this->playerStats.remove(id);
	this->healths.remove(id);
	this->enemies.remove(id);
	this->weapons.remove(id);
	this->histories.remove(id);
	if (id == this->player)
		this->player = NO_ENTITY;
}

void Scene::clear()
{
	this->transforms.clear();
	this->cameras.clear();
	this->meshRenderers.clear();
	this->colliders.clear();
	this->doors.clear();
	this->pickups.clear();
	this->playerStats.clear();
	this->healths.clear();
	this->enemies.clear();
	this->weapons.clear();
	this->histories.clear();
	this->nextId = 0;
	this->player = NO_ENTITY;
	this->time = 0.0f;
	this->shotLog.clear();
	this->mapGrid = MapGrid();
	this->gameEvents = GameEvents();
}

void Scene::logShot(const Ballistics::ShotCommand& shot)
{
	this->shotLog.push_back(shot);
	while (this->shotLog.size() > SHOT_LOG_SIZE)
		this->shotLog.pop_front();
}

Mesh& Scene::cubeMesh()
{
	return this->cube;
}

Mesh& Scene::planeMesh()
{
	return this->plane;
}

Mesh& Scene::quadMesh()
{
	return this->quad;
}

MapGrid& Scene::grid()
{
	return this->mapGrid;
}

GameEvents& Scene::events()
{
	return this->gameEvents;
}
