#include "game/systems/camera_system.hpp"
#include "game/scene.hpp"
#include "game/combat.hpp"
#include "platform/input.hpp"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace
{
	const float MOVE_BLEND_UP = 6.0f;		// ~0,17 s para "andando" por completo
	const float MOVE_BLEND_DOWN = 1.4f;		// ~0,7 s para estabilizar depois de parar
}

CameraSystem::CameraSystem()
	: ignoreFirstMouse(true)
{}

void CameraSystem::update(Scene& scene, const Input& input, float dt)
{
	Transform* transformPtr = scene.transforms.get(scene.player);
	Camera* cameraPtr = scene.cameras.get(scene.player);
	if (!transformPtr || !cameraPtr)
		return;

	Camera& camera = *cameraPtr;
	Transform& transform = *transformPtr;

	if (input.mouseCaptured)
	{
		if (this->ignoreFirstMouse)
		{
			if (input.mouseDeltaX != 0.0f || input.mouseDeltaY != 0.0f)
				this->ignoreFirstMouse = false;
		}
		else
		{
			camera.yaw += input.mouseDeltaX * camera.mouseSensitivity;
			camera.pitch -= input.mouseDeltaY * camera.mouseSensitivity;
			if (camera.pitch > 90.0f)
				camera.pitch = 90.0f;
			if (camera.pitch < -90.0f)
				camera.pitch = -90.0f;
		}
	}

	glm::vec3 forward(
		cos(glm::radians(camera.yaw)),
		0.0f,
		sin(glm::radians(camera.yaw)));
	forward = glm::normalize(forward);
	glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

	glm::vec3 delta(0.0f);
	float distance = camera.moveSpeed * dt;
	if (input.moveForward)
		delta += forward * distance;
	if (input.moveBack)
		delta -= forward * distance;
	if (input.moveRight)
		delta += right * distance;
	if (input.moveLeft)
		delta -= right * distance;

	// Balanço e dispersão da arma: moveBlend sobe rápido ao andar e desce devagar ao parar,
	// então a arma volta ao centro (e a mira fecha) aos poucos, como quem ganha estabilidade.
	if (WeaponInventory* weapons = scene.weapons.get(scene.player))
	{
		bool walking = delta.x != 0.0f || delta.z != 0.0f;
		if (walking)
		{
			weapons->bobTime += dt;
			weapons->moveBlend += MOVE_BLEND_UP * dt;
		}
		else
			weapons->moveBlend -= MOVE_BLEND_DOWN * dt;
		if (weapons->moveBlend > 1.0f)
			weapons->moveBlend = 1.0f;
		if (weapons->moveBlend < 0.0f)
			weapons->moveBlend = 0.0f;
	}

	const Collider* collider = scene.colliders.get(scene.player);
	if (!collider)
	{
		transform.position += delta;
		return;
	}

	// Paredes, portas fechadas e inimigos vivos bloqueiam (eixo por eixo, para deslizar na parede).
	float radius = collider->radius;
	MapGrid& grid = scene.grid();
	float nextX = transform.position.x + delta.x;
	if (!grid.overlapsWall(nextX, transform.position.z, radius)
		&& !Combat::overlapsEnemy(scene, nextX, transform.position.z, radius, scene.player))
		transform.position.x = nextX;
	float nextZ = transform.position.z + delta.z;
	if (!grid.overlapsWall(transform.position.x, nextZ, radius)
		&& !Combat::overlapsEnemy(scene, transform.position.x, nextZ, radius, scene.player))
		transform.position.z = nextZ;
}
