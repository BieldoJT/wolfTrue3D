#include "game/ballistics.hpp"

#include <cmath>
#include <cstdio>
#include <sstream>

namespace Ballistics
{
	unsigned int hash(unsigned int seed, unsigned int n)
	{
		// splitmix32: espalha bem bits vizinhos; inteiros sem sinal dão o mesmo resultado em qualquer máquina.
		unsigned int z = seed + n * 0x9E3779B9u;
		z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
		z = (z ^ (z >> 13)) * 0xC2B2AE35u;
		return z ^ (z >> 16);
	}

	float unit(unsigned int seed, unsigned int n)
	{
		// 24 bits cabem exatos num float: resultado em [0, 1).
		return static_cast<float>(hash(seed, n) >> 8) / 16777216.0f;
	}

	int range(unsigned int seed, unsigned int n, int min, int max)
	{
		if (max <= min)
			return min;
		unsigned int span = static_cast<unsigned int>(max - min) + 1u;
		return min + static_cast<int>(hash(seed, n) % span);
	}

	unsigned int shotSeed(unsigned int sessionSeed, EntityId shooter, unsigned int shotCount)
	{
		return hash(hash(sessionSeed, shooter), shotCount);
	}

	ShotCommand::ShotCommand()
		: shooter(NO_ENTITY), weaponSlot(0), origin(0.0f), aim(0.0f, 0.0f, -1.0f), spread(0.0f), time(0.0f), seed(0)
	{}

	std::string encodeShot(const ShotCommand& shot)
	{
		char buf[256];
		std::snprintf(buf, sizeof(buf), "tiro %u %d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g %u",
			shot.shooter, shot.weaponSlot,
			static_cast<double>(shot.origin.x), static_cast<double>(shot.origin.y), static_cast<double>(shot.origin.z),
			static_cast<double>(shot.aim.x), static_cast<double>(shot.aim.y), static_cast<double>(shot.aim.z),
			static_cast<double>(shot.spread), static_cast<double>(shot.time), shot.seed);
		return buf;
	}

	bool decodeShot(const std::string& line, ShotCommand& out)
	{
		std::istringstream iss(line);
		std::string tag;
		ShotCommand shot;
		if (!(iss >> tag) || tag != "tiro")
			return false;
		if (!(iss >> shot.shooter >> shot.weaponSlot >> shot.origin.x >> shot.origin.y >> shot.origin.z
			>> shot.aim.x >> shot.aim.y >> shot.aim.z >> shot.spread >> shot.time >> shot.seed))
			return false;
		std::string extra;
		if (iss >> extra)
			return false;
		out = shot;
		return true;
	}

	glm::vec3 coneDirection(glm::vec3 dir, float degrees, float u1, float u2)
	{
		if (degrees <= 0.0f)
			return dir;
		// Base ortonormal em volta de dir.
		glm::vec3 helper = std::fabs(dir.y) < 0.9f ? glm::vec3(0.0f, 1.0f, 0.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
		glm::vec3 right = glm::normalize(glm::cross(dir, helper));
		glm::vec3 up = glm::cross(right, dir);
		float radius = std::tan(glm::radians(degrees)) * std::sqrt(u1);
		float angle = u2 * 6.2831853f;
		return glm::normalize(dir + right * (std::cos(angle) * radius) + up * (std::sin(angle) * radius));
	}

	glm::vec3 shotDirection(const ShotCommand& shot)
	{
		return coneDirection(glm::normalize(shot.aim), shot.spread, unit(shot.seed, 0), unit(shot.seed, 1));
	}

	int shotDamage(const ShotCommand& shot, int min, int max)
	{
		return range(shot.seed, 2, min, max);
	}

	glm::vec2 recoilAt(const RecoilPattern& pattern, int index)
	{
		if (pattern.empty())
			return glm::vec2(0.0f);
		if (index < 0)
			index = 0;
		if (index >= static_cast<int>(pattern.size()))
			index = static_cast<int>(pattern.size()) - 1;
		const std::pair<float, float>& p = pattern[static_cast<std::size_t>(index)];
		return glm::vec2(p.first, p.second);
	}

	int recoilIndexFor(const RecoilPattern& pattern, float magnitude)
	{
		// Quantos pontos do começo do padrão cabem em "magnitude": é por onde o spray continua.
		int index = 0;
		for (std::size_t i = 0; i < pattern.size(); ++i)
		{
			glm::vec2 p(pattern[i].first, pattern[i].second);
			if (glm::length(p) > magnitude + 1e-4f)
				break;
			index = static_cast<int>(i) + 1;
		}
		return index;
	}

	glm::vec3 offsetDirection(glm::vec3 dir, float yawDegrees, float pitchDegrees)
	{
		// Mesma convenção da câmera: dir = (cos yaw cos pitch, sin pitch, sin yaw cos pitch).
		dir = glm::normalize(dir);
		float pitch = std::asin(glm::clamp(dir.y, -1.0f, 1.0f)) + glm::radians(pitchDegrees);
		float yaw = std::atan2(dir.z, dir.x) + glm::radians(yawDegrees);
		pitch = glm::clamp(pitch, -1.5607963f, 1.5607963f);
		return glm::vec3(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
	}

	PositionHistory::PositionHistory()
		: head(0), count(0)
	{
		for (int i = 0; i < CAPACITY; ++i)
		{
			this->times[i] = 0.0f;
			this->positions[i] = glm::vec3(0.0f);
		}
	}

	void PositionHistory::push(float time, glm::vec3 position)
	{
		// Mesmo instante de novo (quadro pausado): só atualiza a amostra mais nova.
		if (this->count > 0 && time <= this->times[this->slot(0)])
		{
			this->positions[this->slot(0)] = position;
			return;
		}
		this->times[this->head] = time;
		this->positions[this->head] = position;
		this->head = (this->head + 1) % CAPACITY;
		if (this->count < CAPACITY)
			++this->count;
	}

	int PositionHistory::slot(int age) const
	{
		return (this->head - 1 - age + CAPACITY * 2) % CAPACITY;
	}

	bool PositionHistory::sample(float time, glm::vec3& out) const
	{
		if (this->count == 0)
			return false;
		if (time >= this->times[this->slot(0)])
		{
			out = this->positions[this->slot(0)];
			return true;
		}
		for (int age = 1; age < this->count; ++age)
		{
			int older = this->slot(age);
			int newer = this->slot(age - 1);
			if (time >= this->times[older])
			{
				float span = this->times[newer] - this->times[older];
				float t = span > 0.0f ? (time - this->times[older]) / span : 1.0f;
				out = this->positions[older] + (this->positions[newer] - this->positions[older]) * t;
				return true;
			}
		}
		out = this->positions[this->slot(this->count - 1)];
		return true;
	}

	int PositionHistory::size() const
	{
		return this->count;
	}

	float PositionHistory::oldestTime() const
	{
		return this->count > 0 ? this->times[this->slot(this->count - 1)] : 0.0f;
	}
}
