#include "game/combat.hpp"
#include "game/scene.hpp"

#include <cmath>
#include <cstdlib>

namespace Combat
{
	bool lineOfSight(const MapGrid& grid, glm::vec2 a, glm::vec2 b)
	{
		glm::vec2 delta = b - a;
		float length = glm::length(delta);
		const float step = 0.1f;
		for (float t = step; t < length; t += step)
		{
			glm::vec2 p = a + delta * (t / length);
			if (grid.isSolid(grid.cellAt(p.x), grid.cellAt(p.y)))
				return false;
		}
		return true;
	}

	float rayWallDistance(const MapGrid& grid, glm::vec3 origin, glm::vec3 dir, float maxDistance)
	{
		const float step = 0.02f;
		for (float t = step; t < maxDistance; t += step)
		{
			glm::vec3 p = origin + dir * t;
			if (p.y < -0.5f || p.y > 0.5f)
				return t;
			if (grid.isSolid(grid.cellAt(p.x), grid.cellAt(p.z)))
				return t;
		}
		return maxDistance;
	}

	float rayCylinder(glm::vec3 origin, glm::vec3 dir, glm::vec2 center, float radius, float bottom, float top)
	{
		// |o.xz + t*d.xz - c|^2 = r^2
		float ox = origin.x - center.x;
		float oz = origin.z - center.y;
		float a = dir.x * dir.x + dir.z * dir.z;
		if (a < 1e-6f)
			return -1.0f;
		float b = 2.0f * (ox * dir.x + oz * dir.z);
		float c = ox * ox + oz * oz - radius * radius;
		float disc = b * b - 4.0f * a * c;
		if (disc < 0.0f)
			return -1.0f;
		float sq = std::sqrt(disc);
		float t0 = (-b - sq) / (2.0f * a);
		float t1 = (-b + sq) / (2.0f * a);
		const float candidates[2] = {t0, t1};
		for (int i = 0; i < 2; ++i)
		{
			float t = candidates[i];
			if (t < 0.0f)
				continue;
			float y = origin.y + dir.y * t;
			if (y >= bottom && y <= top)
				return t;
		}
		return -1.0f;
	}

	void damage(Scene& scene, EntityId target, int amount)
	{
		Health* health = scene.healths.get(target);
		if (!health || health->hp <= 0)
			return;
		health->hp -= amount;
		if (health->hp < 0)
			health->hp = 0;
		health->hurtTimer = 0.4f;
	}

	glm::vec3 spreadDirection(glm::vec3 dir, float degrees)
	{
		if (degrees <= 0.0f)
			return dir;
		// Base ortonormal em volta de dir.
		glm::vec3 helper = std::fabs(dir.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
		glm::vec3 right = glm::normalize(glm::cross(dir, helper));
		glm::vec3 up = glm::cross(right, dir);
		float radius = std::tan(glm::radians(degrees)) * std::sqrt(random01());
		float angle = random01() * 6.2831853f;
		return glm::normalize(dir + right * (std::cos(angle) * radius) + up * (std::sin(angle) * radius));
	}

	float currentSpread(float still, float moving, float moveBlend)
	{
		return still + (moving - still) * moveBlend;
	}

	int randomRange(int min, int max)
	{
		if (max <= min)
			return min;
		return min + std::rand() % (max - min + 1);
	}

	float random01()
	{
		return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
	}

	bool overlapsEnemy(Scene& scene, float x, float z, float radius, EntityId ignore)
	{
		for (std::size_t i = 0; i < scene.enemies.size(); ++i)
		{
			EntityId id = scene.enemies.ownerAt(i);
			if (id == ignore || scene.enemies.at(i).state == Enemy::Dead)
				continue;
			const Transform* t = scene.transforms.get(id);
			if (!t)
				continue;
			float dx = t->position.x - x;
			float dz = t->position.z - z;
			const Collider* c = scene.colliders.get(id);
			float r = radius + (c ? c->radius : ENEMY_RADIUS);
			if (dx * dx + dz * dz < r * r)
				return true;
		}
		return false;
	}
}
