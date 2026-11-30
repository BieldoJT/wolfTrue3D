#ifndef GAME_COMBAT_HPP
# define GAME_COMBAT_HPP

# include "game/ecs.hpp"

# include <glm/glm.hpp>

class Scene;
class MapGrid;

// Funções compartilhadas por arma, IA e portas.
namespace Combat
{
	const float ENEMY_RADIUS = 0.3f;	// cilindro de acerto e de colisão dos inimigos
	const float ENEMY_TOP = 0.4f;		// altura do topo do inimigo (chão em -0.5)

	// Nada sólido (parede, 'X', porta fechada) entre a e b no plano XZ.
	bool lineOfSight(const MapGrid& grid, glm::vec2 a, glm::vec2 b);
	// Distância até a primeira parede/porta fechada, chão ou teto ao longo do raio (dir normalizado).
	float rayWallDistance(const MapGrid& grid, glm::vec3 origin, glm::vec3 dir, float maxDistance);
	// Raio x cilindro vertical; retorna t >= 0 ou -1 se não acerta.
	float rayCylinder(glm::vec3 origin, glm::vec3 dir, glm::vec2 center, float radius, float bottom, float top);
	// Tira vida (marca hurtTimer). Quem cuida de morte/dor é o sistema do dono.
	void damage(Scene& scene, EntityId target, int amount);
	// Desvia dir aleatoriamente dentro de um cone de meio-ângulo "degrees" (distribuição uniforme no disco).
	glm::vec3 spreadDirection(glm::vec3 dir, float degrees);
	// Dispersão atual da arma: interpola parado -> andando por moveBlend (0-1).
	float currentSpread(float still, float moving, float moveBlend);
	int randomRange(int min, int max);
	float random01();
	// Algum inimigo vivo encosta no círculo (x, z, radius)?
	bool overlapsEnemy(Scene& scene, float x, float z, float radius, EntityId ignore);
}

#endif
