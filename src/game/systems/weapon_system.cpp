#include "game/systems/weapon_system.hpp"
#include "game/combat.hpp"
#include "game/scene.hpp"
#include "platform/input.hpp"

#include <cmath>

namespace
{
	const float FLASH_TIME = 0.12f;
	const float BLOOM_RECOVERY_DELAY = 0.15f;	// pausa sem atirar antes de a dispersão acumulada começar a cair
	const float NOISE_RADIUS = 8.0f;	// tiro alerta inimigos até esta distância

	void startReload(WeaponInventory& inv, const PlayerStats& stats, const WeaponDef& def)
	{
		if (inv.reloadTimer > 0.0f || inv.clip[def.slot] >= def.magazine || stats.ammo <= 0)
			return;
		inv.reloadTimer = def.reloadTime > 0.0f ? def.reloadTime : 0.001f;
		inv.reloadTotal = inv.reloadTimer;
	}

	void finishReload(WeaponInventory& inv, PlayerStats& stats, const WeaponDef& def)
	{
		int need = def.magazine - inv.clip[def.slot];
		int take = need < stats.ammo ? need : stats.ammo;
		inv.clip[def.slot] += take;
		stats.ammo -= take;
	}

	void alertEnemies(Scene& scene, glm::vec3 origin)
	{
		for (std::size_t i = 0; i < scene.enemies.size(); ++i)
		{
			Enemy& enemy = scene.enemies.at(i);
			const Transform* t = scene.transforms.get(scene.enemies.ownerAt(i));
			if (!t || enemy.state == Enemy::Dead)
				continue;
			float dx = t->position.x - origin.x;
			float dz = t->position.z - origin.z;
			if (dx * dx + dz * dz <= NOISE_RADIUS * NOISE_RADIUS)
				enemy.alerted = true;
		}
	}

	// Hitscan do centro da tela: primeiro inimigo vivo antes da primeira parede.
	void shoot(Scene& scene, const Transform& player, const Camera& camera, const WeaponDef& def, float spread)
	{
		float yaw = glm::radians(camera.yaw);
		float pitch = glm::radians(camera.pitch);
		glm::vec3 dir(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
		// Andando a bala sai mais longe do centro da mira (cone de "spread" graus).
		dir = Combat::spreadDirection(glm::normalize(dir), spread);
		glm::vec3 origin = player.position;
		float best = Combat::rayWallDistance(scene.grid(), origin, dir, def.range * scene.grid().cellSize);
		EntityId hit = NO_ENTITY;

		for (std::size_t i = 0; i < scene.enemies.size(); ++i)
		{
			if (scene.enemies.at(i).state == Enemy::Dead)
				continue;
			EntityId id = scene.enemies.ownerAt(i);
			const Transform* t = scene.transforms.get(id);
			if (!t)
				continue;
			const EnemyDef& def = scene.enemies.at(i).def;
			float d = Combat::rayCylinder(origin, dir, glm::vec2(t->position.x, t->position.z),
				Combat::ENEMY_RADIUS * def.width, -0.5f, -0.5f + def.height * Combat::ENEMY_TOP);
			if (d >= 0.0f && d < best)
			{
				best = d;
				hit = id;
			}
		}
		if (hit != NO_ENTITY)
			Combat::damage(scene, hit, Combat::randomRange(def.damageMin, def.damageMax));
		alertEnemies(scene, origin);
	}
}

void WeaponSystem::requestSwitch(Scene& scene, WeaponInventory& inv, int slot)
{
	if (slot <= 0 || slot >= WeaponInventory::SLOTS || !inv.owned[slot])
		return;
	if (inv.switchTimer > 0.0f)
	{
		inv.pendingSlot = slot;	// já trocando: só muda o destino
		return;
	}
	if (slot == inv.current)
		return;
	if (inv.reloadTimer > 0.0f)
	{
		// Troca no meio da recarga cancela: as balas não entram no pente.
		inv.reloadTimer = 0.0f;
		scene.events().show("RECARGA CANCELADA");
	}
	inv.pendingSlot = slot;
	inv.switchTimer = WeaponInventory::switchTime();
	inv.bloom = 0.0f;	// a arma nova começa estável
}

void WeaponSystem::update(Scene& scene, const Input& input, float dt, const std::map<int, WeaponDef>& weapons)
{
	WeaponInventory* inv = scene.weapons.get(scene.player);
	PlayerStats* stats = scene.playerStats.get(scene.player);
	const Transform* transform = scene.transforms.get(scene.player);
	const Camera* camera = scene.cameras.get(scene.player);
	const Health* health = scene.healths.get(scene.player);
	if (!inv || !stats || !transform || !camera || (health && health->hp <= 0))
		return;

	inv->cooldown -= dt;
	inv->flashTimer -= dt;
	inv->sinceShot += dt;

	if (input.weaponSlot > 0 && weapons.find(input.weaponSlot) != weapons.end())
		requestSwitch(scene, *inv, input.weaponSlot);

	// Troca animada: na metade a arma de baixo vira a nova; até o fim não atira nem recarrega.
	if (inv->switchTimer > 0.0f)
	{
		float half = WeaponInventory::switchTime() * 0.5f;
		bool wasLowering = inv->switchTimer > half;
		inv->switchTimer -= dt;
		if (wasLowering && inv->switchTimer <= half)
			inv->current = inv->pendingSlot;
		if (inv->switchTimer <= 0.0f)
		{
			inv->switchTimer = 0.0f;
			inv->current = inv->pendingSlot;
		}
		if (!input.mouseDown)
			inv->triggerReady = true;
		return;
	}

	std::map<int, WeaponDef>::const_iterator it = weapons.find(inv->current);
	if (it == weapons.end())
		return;
	const WeaponDef& def = it->second;

	// Dispersão acumulada pelos tiros seguidos: cai depois de uma pausa curta sem atirar.
	if (inv->sinceShot > BLOOM_RECOVERY_DELAY)
	{
		inv->bloom -= def.spreadRecovery * dt;
		if (inv->bloom < 0.0f)
			inv->bloom = 0.0f;
	}

	// Recarga
	if (input.reload)
		startReload(*inv, *stats, def);
	if (inv->reloadTimer > 0.0f)
	{
		inv->reloadTimer -= dt;
		if (inv->reloadTimer <= 0.0f)
		{
			inv->reloadTimer = 0.0f;
			finishReload(*inv, *stats, def);
		}
		return;
	}

	// Tiro: "semi" exige soltar o botão entre tiros; "auto" atira enquanto segura.
	bool trigger = input.mouseDown && input.mouseCaptured;
	if (!trigger)
	{
		inv->triggerReady = true;
		return;
	}
	if (!inv->triggerReady || inv->cooldown > 0.0f)
		return;

	if (inv->clip[def.slot] <= 0)
	{
		// Pente vazio: recarrega sozinho (automática volta a atirar se o botão continuar apertado).
		if (stats->ammo > 0)
		{
			startReload(*inv, *stats, def);
			if (!def.automatic)
				inv->triggerReady = false;
		}
		else
		{
			inv->triggerReady = false;
			scene.events().show("SEM MUNICAO");
		}
		return;
	}

	inv->clip[def.slot] -= 1;
	inv->cooldown = 1.0f / def.fireRate;
	inv->flashTimer = FLASH_TIME;
	if (!def.automatic)
		inv->triggerReady = false;
	// O tiro usa a dispersão de antes dele (o primeiro tiro é preciso); depois ela cresce até o teto da arma.
	shoot(scene, *transform, *camera, def,
		Combat::currentSpread(def.spreadStill, def.spreadMoving, inv->moveBlend) + inv->bloom);
	inv->bloom += def.spreadPerShot;
	if (inv->bloom > def.spreadMaxShots)
		inv->bloom = def.spreadMaxShots;
	inv->sinceShot = 0.0f;
}
