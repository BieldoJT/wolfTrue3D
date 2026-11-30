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
	// Pausa sem atirar, contada a partir de quando o próximo tiro já podia sair, antes de o recuo voltar.
	const float RECOIL_RECOVERY_DELAY = 0.15f;
	const float DEFAULT_RECOIL_RECOVERY = 10.0f;	// graus/s, para arma sem linha "recuo" voltar o que sobrou
	const float VIEW_KICK = 0.5f;		// fração do recuo que a câmera mostra (o resto só a bala leva), estilo CS
	const float MAX_REWIND = 0.25f;		// quanto o registro de acerto volta no tempo para achar o alvo (s)

	void startReload(Scene& scene, WeaponInventory& inv, const PlayerStats& stats, const WeaponDef& def)
	{
		if (inv.reloadTimer > 0.0f || inv.clip[def.slot] >= def.magazine || stats.ammo <= 0)
			return;
		inv.reloadTimer = def.reloadTime > 0.0f ? def.reloadTime : 0.001f;
		inv.reloadTotal = inv.reloadTimer;
		inv.sprayIndex = 0;
		scene.events().play("recarga", def.name);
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

	// Monta o comando do tiro a partir da câmera e do recuo (sem a dispersão aleatória, que sai da semente).
	Ballistics::ShotCommand buildShot(const Scene& scene, EntityId shooter, const Transform& player,
		const Camera& camera, const WeaponInventory& inv, float spread)
	{
		float yaw = glm::radians(camera.yaw);
		float pitch = glm::radians(camera.pitch);
		glm::vec3 dir(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
		Ballistics::ShotCommand shot;
		shot.shooter = shooter;
		shot.weaponSlot = inv.current;
		shot.origin = player.position;
		// A câmera já mostra parte do recuo (viewX/Y); a bala leva o resto.
		shot.aim = Ballistics::offsetDirection(dir, inv.recoilX - inv.viewX, inv.recoilY - inv.viewY);
		shot.spread = spread;
		shot.time = scene.time;
		shot.seed = Ballistics::shotSeed(scene.sessionSeed, shooter, inv.shotCount);
		return shot;
	}

	// Recuo voltando ao centro (depois de uma pausa sem atirar) e a parte dele que a câmera mostra.
	void updateRecoil(WeaponInventory& inv, Camera& camera, const WeaponDef* def, float dt)
	{
		float interval = def && def->fireRate > 0.0f ? 1.0f / def->fireRate : 0.0f;
		if (inv.sinceShot > interval + RECOIL_RECOVERY_DELAY && (inv.recoilX != 0.0f || inv.recoilY != 0.0f))
		{
			float speed = def && def->recoilRecovery > 0.0f ? def->recoilRecovery : DEFAULT_RECOIL_RECOVERY;
			float length = std::sqrt(inv.recoilX * inv.recoilX + inv.recoilY * inv.recoilY);
			float left = length - speed * dt;
			if (left <= 0.0f)
			{
				inv.recoilX = 0.0f;
				inv.recoilY = 0.0f;
				left = 0.0f;
			}
			else
			{
				inv.recoilX *= left / length;
				inv.recoilY *= left / length;
			}
			// Atirar de novo no meio da volta continua o padrão de onde a mira está.
			int index = def ? Ballistics::recoilIndexFor(def->recoilPattern, left) : 0;
			if (index < inv.sprayIndex)
				inv.sprayIndex = index;
		}
		float targetX = inv.recoilX * VIEW_KICK;
		float targetY = inv.recoilY * VIEW_KICK;
		camera.yaw += targetX - inv.viewX;
		camera.pitch += targetY - inv.viewY;
		if (camera.pitch > 89.0f)
			camera.pitch = 89.0f;
		if (camera.pitch < -89.0f)
			camera.pitch = -89.0f;
		inv.viewX = targetX;
		inv.viewY = targetY;
	}
}

EntityId WeaponSystem::resolveShot(Scene& scene, const Ballistics::ShotCommand& shot, const WeaponDef& def)
{
	glm::vec3 dir = Ballistics::shotDirection(shot);
	float best = Combat::rayWallDistance(scene.grid(), shot.origin, dir, def.range * scene.grid().cellSize);
	EntityId hit = NO_ENTITY;
	// Os alvos são testados onde estavam no instante do tiro (no máximo MAX_REWIND atrás).
	float when = shot.time < scene.time - MAX_REWIND ? scene.time - MAX_REWIND : shot.time;

	for (std::size_t i = 0; i < scene.enemies.size(); ++i)
	{
		if (scene.enemies.at(i).state == Enemy::Dead)
			continue;
		EntityId id = scene.enemies.ownerAt(i);
		const Transform* t = scene.transforms.get(id);
		if (!t)
			continue;
		glm::vec3 position = t->position;
		if (const PositionHistory* history = scene.histories.get(id))
			history->sample(when, position);
		const EnemyDef& enemy = scene.enemies.at(i).def;
		float d = Combat::rayCylinder(shot.origin, dir, glm::vec2(position.x, position.z),
			Combat::ENEMY_RADIUS * enemy.width, -0.5f, -0.5f + enemy.height * Combat::ENEMY_TOP);
		if (d >= 0.0f && d < best)
		{
			best = d;
			hit = id;
		}
	}
	if (hit != NO_ENTITY)
		Combat::damage(scene, hit, Ballistics::shotDamage(shot, def.damageMin, def.damageMax));
	alertEnemies(scene, shot.origin);
	return hit;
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
	inv.sprayIndex = 0;
}

void WeaponSystem::update(Scene& scene, const Input& input, float dt, const std::map<int, WeaponDef>& weapons)
{
	WeaponInventory* inv = scene.weapons.get(scene.player);
	PlayerStats* stats = scene.playerStats.get(scene.player);
	const Transform* transform = scene.transforms.get(scene.player);
	Camera* camera = scene.cameras.get(scene.player);
	const Health* health = scene.healths.get(scene.player);
	if (!inv || !stats || !transform || !camera || (health && health->hp <= 0))
		return;

	inv->cooldown -= dt;
	inv->flashTimer -= dt;
	inv->sinceShot += dt;

	if (input.weaponSlot > 0 && weapons.find(input.weaponSlot) != weapons.end())
		requestSwitch(scene, *inv, input.weaponSlot);

	std::map<int, WeaponDef>::const_iterator held = weapons.find(inv->current);
	updateRecoil(*inv, *camera, held != weapons.end() ? &held->second : 0, dt);

	// Troca animada: na metade a arma de baixo vira a nova; até o fim não atira nem recarrega.
	if (inv->switchTimer > 0.0f)
	{
		float half = WeaponInventory::switchTime() * 0.5f;
		bool wasLowering = inv->switchTimer > half;
		inv->switchTimer -= dt;
		if (wasLowering && inv->switchTimer <= half)
		{
			inv->current = inv->pendingSlot;
			std::map<int, WeaponDef>::const_iterator raised = weapons.find(inv->current);
			scene.events().play("troca", raised != weapons.end() ? raised->second.name : std::string());
		}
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
		startReload(scene, *inv, *stats, def);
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
			startReload(scene, *inv, *stats, def);
			if (!def.automatic)
				inv->triggerReady = false;
		}
		else
		{
			inv->triggerReady = false;
			scene.events().show("SEM MUNICAO");
			scene.events().play("sem_municao", def.name);
		}
		return;
	}

	inv->clip[def.slot] -= 1;
	inv->cooldown = 1.0f / def.fireRate;
	inv->flashTimer = FLASH_TIME;
	scene.events().play("tiro", def.name);
	if (!def.automatic)
		inv->triggerReady = false;
	// O tiro usa a dispersão e o recuo de antes dele (o primeiro tiro é preciso); depois os dois crescem.
	Ballistics::ShotCommand shot = buildShot(scene, scene.player, *transform, *camera, *inv,
		Combat::currentSpread(def.spreadStill, def.spreadMoving, inv->moveBlend) + inv->bloom);
	scene.logShot(shot);
	inv->shotCount += 1;
	resolveShot(scene, shot, def);
	glm::vec2 recoil = Ballistics::recoilAt(def.recoilPattern, inv->sprayIndex);
	inv->recoilX = recoil.x;
	inv->recoilY = recoil.y;
	inv->sprayIndex += 1;
	inv->sinceShot = 0.0f;
	updateRecoil(*inv, *camera, &def, 0.0f);	// a câmera sobe já neste quadro
	inv->bloom += def.spreadPerShot;
	if (inv->bloom > def.spreadMaxShots)
		inv->bloom = def.spreadMaxShots;
}
