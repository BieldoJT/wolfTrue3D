#include "game/systems/enemy_system.hpp"
#include "game/systems/map_build_system.hpp"
#include "game/combat.hpp"
#include "game/scene.hpp"
#include "map/map_data.hpp"

#include <cmath>
#include <deque>
#include <utility>
#include <vector>

namespace
{
	const float SIGHT_INTERVAL = 0.2f;
	const float PATH_INTERVAL = 0.5f;
	const float FIELD_OF_VIEW = 75.0f;		// graus para cada lado da direção em que anda
	const float AIM_TIME = 0.35f;
	const float SHOOT_TIME = 0.2f;
	const float PAIN_TIME = 0.25f;
	const float PATROL_SPEED = 0.4f;		// fração da velocidade do catálogo
	const float PATROL_RADIUS = 2;			// células ao redor de onde nasceu
	const float MOVE_RADIUS = 0.25f;
	const float KEEP_DISTANCE = 0.7f;		// não encosta no jogador

	bool walkable(const MapGrid& grid, int col, int row, bool allowDoors)
	{
		char c = grid.cell(col, row);
		if (c == '\0' || isMapSolidCell(c))
			return false;
		return allowDoors || !isMapDoorCell(c);
	}

	// BFS na grade (portas contam como passagem). Retorna o primeiro passo ou (-1, -1).
	std::pair<int, int> nextStep(const MapGrid& grid, int fromCol, int fromRow, int toCol, int toRow)
	{
		std::pair<int, int> none(-1, -1);
		if (fromCol == toCol && fromRow == toRow)
			return none;
		int rows = static_cast<int>(grid.rows.size());
		int cols = 0;
		for (int r = 0; r < rows; ++r)
			if (static_cast<int>(grid.rows[static_cast<std::size_t>(r)].size()) > cols)
				cols = static_cast<int>(grid.rows[static_cast<std::size_t>(r)].size());
		if (cols == 0)
			return none;

		std::vector<int> parent(static_cast<std::size_t>(rows * cols), -2);
		std::deque<int> queue;
		int start = fromRow * cols + fromCol;
		int goal = toRow * cols + toCol;
		if (start < 0 || start >= rows * cols || goal < 0 || goal >= rows * cols)
			return none;
		parent[static_cast<std::size_t>(start)] = -1;
		queue.push_back(start);
		const int dc[4] = {1, -1, 0, 0};
		const int dr[4] = {0, 0, 1, -1};

		while (!queue.empty())
		{
			int cur = queue.front();
			queue.pop_front();
			if (cur == goal)
				break;
			int c = cur % cols;
			int r = cur / cols;
			for (int i = 0; i < 4; ++i)
			{
				int nc = c + dc[i];
				int nr = r + dr[i];
				if (nc < 0 || nr < 0 || nc >= cols || nr >= rows || !walkable(grid, nc, nr, true))
					continue;
				int n = nr * cols + nc;
				if (parent[static_cast<std::size_t>(n)] != -2)
					continue;
				parent[static_cast<std::size_t>(n)] = cur;
				queue.push_back(n);
			}
		}
		if (parent[static_cast<std::size_t>(goal)] == -2)
			return none;
		int step = goal;
		while (parent[static_cast<std::size_t>(step)] != start)
			step = parent[static_cast<std::size_t>(step)];
		return std::make_pair(step % cols, step / cols);
	}

	void openDoorAt(Scene& scene, int col, int row)
	{
		for (std::size_t i = 0; i < scene.doors.size(); ++i)
		{
			Door& door = scene.doors.at(i);
			if (door.col != col || door.row != row || door.locked)
				continue;
			if (door.state == Door::Closed || door.state == Door::Closing)
				door.state = Door::Opening;
			else if (door.state == Door::Open)
				door.timer = 0.0f;
		}
	}

	// Anda em direção ao centro da célula alvo. Retorna true se se moveu.
	bool moveToward(Scene& scene, EntityId self, Enemy& enemy, Transform& t, float speed, float dt)
	{
		if (enemy.targetCol < 0)
			return false;
		MapGrid& grid = scene.grid();
		glm::vec2 target(static_cast<float>(enemy.targetCol) * grid.cellSize,
			static_cast<float>(enemy.targetRow) * grid.cellSize);
		glm::vec2 pos(t.position.x, t.position.z);
		glm::vec2 delta = target - pos;
		float dist = glm::length(delta);
		if (dist < 0.02f)
		{
			enemy.targetCol = -1;
			return false;
		}
		glm::vec2 dir = delta / dist;
		enemy.facing = std::atan2(dir.y, dir.x);
		float step = speed * dt;
		if (step > dist)
			step = dist;

		if (isMapDoorCell(grid.cell(enemy.targetCol, enemy.targetRow)))
			openDoorAt(scene, enemy.targetCol, enemy.targetRow);

		const Transform* player = scene.transforms.get(scene.player);
		bool moved = false;
		float nx = t.position.x + dir.x * step;
		float nz = t.position.z + dir.y * step;
		bool nearPlayerX = player && glm::length(glm::vec2(nx - player->position.x, t.position.z - player->position.z)) < KEEP_DISTANCE;
		if (!grid.overlapsWall(nx, t.position.z, MOVE_RADIUS) && !nearPlayerX)
		{
			t.position.x = nx;
			moved = true;
		}
		bool nearPlayerZ = player && glm::length(glm::vec2(t.position.x - player->position.x, nz - player->position.z)) < KEEP_DISTANCE;
		if (!grid.overlapsWall(t.position.x, nz, MOVE_RADIUS) && !nearPlayerZ)
		{
			t.position.z = nz;
			moved = true;
		}
		(void)self;
		return moved;
	}

	bool canSee(Scene& scene, const Enemy& enemy, const Transform& t, const Transform& player)
	{
		glm::vec2 a(t.position.x, t.position.z);
		glm::vec2 b(player.position.x, player.position.z);
		glm::vec2 delta = b - a;
		float dist = glm::length(delta);
		if (dist > enemy.def.sight * scene.grid().cellSize)
			return false;
		if (!enemy.alerted && dist > 1.0f)
		{
			float angle = std::atan2(delta.y, delta.x) - enemy.facing;
			while (angle > 3.14159265f)
				angle -= 6.2831853f;
			while (angle < -3.14159265f)
				angle += 6.2831853f;
			if (std::fabs(angle) > glm::radians(FIELD_OF_VIEW))
				return false;
		}
		return Combat::lineOfSight(scene.grid(), a, b);
	}

	void pickPatrolTarget(const MapGrid& grid, Enemy& enemy, int col, int row)
	{
		if (Combat::random01() < 0.3f)
			return;	// às vezes fica parado olhando
		const int dc[4] = {1, -1, 0, 0};
		const int dr[4] = {0, 0, 1, -1};
		int first = Combat::randomRange(0, 3);
		for (int k = 0; k < 4; ++k)
		{
			int i = (first + k) % 4;
			int nc = col + dc[i];
			int nr = row + dr[i];
			if (std::abs(nc - enemy.homeCol) > PATROL_RADIUS || std::abs(nr - enemy.homeRow) > PATROL_RADIUS)
				continue;
			if (!walkable(grid, nc, nr, false))
				continue;
			enemy.targetCol = nc;
			enemy.targetRow = nr;
			return;
		}
	}

	struct Drop
	{
		char symbol;
		float x;
		float z;
	};
}

const float Enemy::DEATH_FPS = 10.0f;
const float Enemy::CORPSE_FPS = 8.0f;

namespace
{
	// Coluna da folha "timer" segundos depois da morte: os quadros de morte uma vez, depois o corpo em laço.
	int deathFrame(const EnemyDef& def, float timer)
	{
		int death = def.deathFrames > 0 ? def.deathFrames : 1;
		int step = static_cast<int>(timer * Enemy::DEATH_FPS);
		if (step < death)
			return Enemy::FrameDead + step;
		if (def.corpseFrames <= 0)
			return Enemy::FrameDead + death - 1;
		float corpseTime = timer - static_cast<float>(death) / Enemy::DEATH_FPS;
		int loop = static_cast<int>(corpseTime * Enemy::CORPSE_FPS) % def.corpseFrames;
		return Enemy::FrameDead + death + loop;
	}
}

void EnemySystem::update(Scene& scene, float dt, const std::map<char, ItemDef>& items)
{
	for (std::size_t i = 0; i < scene.healths.size(); ++i)
		if (scene.healths.at(i).hurtTimer > 0.0f)
			scene.healths.at(i).hurtTimer -= dt;

	const Transform* playerPtr = scene.transforms.get(scene.player);
	const Health* playerHealth = scene.healths.get(scene.player);
	if (!playerPtr)
		return;
	Transform player = *playerPtr;	// cópia: a store de transforms não muda dentro do laço
	bool playerAlive = !playerHealth || playerHealth->hp > 0;
	MapGrid& grid = scene.grid();
	std::vector<Drop> drops;

	for (std::size_t i = 0; i < scene.enemies.size(); ++i)
	{
		Enemy& enemy = scene.enemies.at(i);
		EntityId id = scene.enemies.ownerAt(i);
		Transform* t = scene.transforms.get(id);
		Health* health = scene.healths.get(id);
		MeshRenderer* renderer = scene.meshRenderers.get(id);
		if (!t || !health || !renderer)
			continue;

		renderer->facing = enemy.facing;	// a câmera escolhe a vista (8 direções) por ele
		if (enemy.state == Enemy::Dead)
		{
			enemy.timer += dt;
			renderer->frame = deathFrame(enemy.def, enemy.timer);
			continue;
		}
		if (health->hp <= 0)
		{
			enemy.state = Enemy::Dead;
			enemy.timer = 0.0f;
			renderer->frame = Enemy::FrameDead;
			scene.colliders.remove(id);
			scene.events().playAt("inimigo_morte", enemy.def.name, t->position.x, t->position.z);
			if (enemy.def.drop != '\0')
			{
				Drop drop = {enemy.def.drop, t->position.x, t->position.z};
				drops.push_back(drop);
			}
			continue;
		}

		enemy.timer += dt;
		enemy.fireCooldown -= dt;
		glm::vec2 toPlayer(player.position.x - t->position.x, player.position.z - t->position.z);
		float dist = glm::length(toPlayer);
		int col = grid.cellAt(t->position.x);
		int row = grid.cellAt(t->position.z);

		// Levou tiro: dor rápida e passa a saber onde o jogador está.
		bool wasAlerted = enemy.alerted;
		bool hurt = health->hp < enemy.lastHp;
		enemy.lastHp = health->hp;
		if (hurt)
		{
			enemy.state = Enemy::Pain;
			enemy.timer = 0.0f;
			enemy.alerted = true;
			scene.events().playAt("inimigo_dor", enemy.def.name, t->position.x, t->position.z);
		}

		enemy.sightTimer -= dt;
		bool sees = false;
		if (playerAlive && enemy.sightTimer <= 0.0f)
		{
			enemy.sightTimer = SIGHT_INTERVAL;
			sees = canSee(scene, enemy, *t, player);
			if (sees)
				enemy.alerted = true;
		}
		// Viu o jogador agora (quem levou tiro já gritou de dor; quem ouviu um tiro fica quieto).
		if (!wasAlerted && enemy.alerted && !hurt)
			scene.events().playAt("inimigo_alerta", enemy.def.name, t->position.x, t->position.z);
		if (enemy.state == Enemy::Patrol && enemy.alerted && playerAlive)
		{
			enemy.state = Enemy::Chase;
			enemy.timer = 0.0f;
			enemy.targetCol = -1;
			enemy.pathTimer = 0.0f;
		}

		bool moved = false;
		float range = enemy.def.range * grid.cellSize;
		switch (enemy.state)
		{
			case Enemy::Patrol:
				if (enemy.targetCol < 0 && enemy.timer > 0.8f)
				{
					enemy.timer = 0.0f;
					pickPatrolTarget(grid, enemy, col, row);
				}
				moved = moveToward(scene, id, enemy, *t, enemy.def.speed * PATROL_SPEED, dt);
				break;

			case Enemy::Chase:
				if (!playerAlive)
				{
					enemy.state = Enemy::Patrol;
					enemy.alerted = false;
					break;
				}
				if (sees && dist <= range && enemy.fireCooldown <= 0.0f)
				{
					enemy.state = Enemy::Aim;
					enemy.timer = 0.0f;
					enemy.targetCol = -1;
					break;
				}
				enemy.pathTimer -= dt;
				if (enemy.targetCol < 0 || enemy.pathTimer <= 0.0f)
				{
					enemy.pathTimer = PATH_INTERVAL;
					std::pair<int, int> step = nextStep(grid, col, row,
						grid.cellAt(player.position.x), grid.cellAt(player.position.z));
					enemy.targetCol = step.first;
					enemy.targetRow = step.second;
				}
				moved = moveToward(scene, id, enemy, *t, enemy.def.speed, dt);
				break;

			case Enemy::Aim:
				enemy.facing = std::atan2(toPlayer.y, toPlayer.x);
				if (enemy.timer >= AIM_TIME)
				{
					glm::vec2 a(t->position.x, t->position.z);
					glm::vec2 b(player.position.x, player.position.z);
					if (playerAlive && dist <= range && Combat::lineOfSight(grid, a, b))
					{
						// Chance de acerto cai com a distância (metade no limite do alcance).
						float chance = enemy.def.accuracy * (1.0f - 0.5f * dist / range);
						if (Combat::random01() < chance)
							Combat::damage(scene, scene.player,
								Combat::randomRange(enemy.def.damageMin, enemy.def.damageMax));
						enemy.state = Enemy::Shoot;
						enemy.fireCooldown = 1.0f / enemy.def.fireRate;
						scene.events().playAt("inimigo_tiro", enemy.def.name, t->position.x, t->position.z);
					}
					else
						enemy.state = Enemy::Chase;
					enemy.timer = 0.0f;
				}
				break;

			case Enemy::Shoot:
				if (enemy.timer >= SHOOT_TIME)
				{
					enemy.state = Enemy::Chase;
					enemy.timer = 0.0f;
				}
				break;

			case Enemy::Pain:
				if (enemy.timer >= PAIN_TIME)
				{
					enemy.state = Enemy::Chase;
					enemy.timer = 0.0f;
					enemy.targetCol = -1;
				}
				break;

			case Enemy::Dead:
				break;
		}

		// Quadro do sprite
		if (enemy.state == Enemy::Aim)
			renderer->frame = Enemy::FrameAim;
		else if (enemy.state == Enemy::Shoot)
			renderer->frame = Enemy::FrameShoot;
		else if (enemy.state == Enemy::Pain)
			renderer->frame = Enemy::FramePain;
		else if (moved)
		{
			enemy.walkTime += dt;
			const int cycle[4] = {Enemy::FrameWalk1, Enemy::FrameWalk2, Enemy::FrameWalk3, Enemy::FrameWalk2};
			renderer->frame = cycle[static_cast<int>(enemy.walkTime * 6.0f) % 4];
		}
		else
			renderer->frame = Enemy::FrameIdle;
	}

	for (std::size_t i = 0; i < drops.size(); ++i)
	{
		std::map<char, ItemDef>::const_iterator item = items.find(drops[i].symbol);
		if (item != items.end())
			MapBuildSystem::spawnItem(scene, item->second, drops[i].x, drops[i].z);
	}
}
