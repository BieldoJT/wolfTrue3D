#include "game/systems/render_system.hpp"
#include "game/scene.hpp"
#include "platform/window.hpp"
#include "render/shader.hpp"
#include "render/mesh.hpp"
#include "render/texture.hpp"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
	// Quadros da folha de arma (256x64): parada, tiro, recuo, recarga.
	enum WeaponFrame
	{
		WeaponIdle,
		WeaponFire,
		WeaponRecoil,
		WeaponReload,
		WeaponFrameCount
	};

	void setFrame(Shader& shader, int frame, int frameCount)
	{
		if (frameCount < 1)
			frameCount = 1;
		float w = 1.0f / static_cast<float>(frameCount);
		shader.setVec4("uvRect", static_cast<float>(frame) * w, 0.0f, w, 1.0f);
	}
}

RenderSystem::RenderSystem()
	: missingTextureId(-1)
{}

void RenderSystem::draw(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
	const std::map<int, WeaponDef>& weapons)
{
	// O tamanho da janela pode mudar (menu de opções, redimensionar): refaz o viewport todo quadro.
	glViewport(0, 0, window.width(), window.height());
	glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	const Transform* cameraTransform = scene.transforms.get(scene.player);
	const Camera* cameraPtr = scene.cameras.get(scene.player);
	if (!cameraTransform || !cameraPtr)
		return;

	const Camera& camera = *cameraPtr;
	glm::vec3 position = cameraTransform->position;
	float yawRad = glm::radians(camera.yaw);
	float pitchRad = glm::radians(camera.pitch);
	glm::vec3 front(
		cos(yawRad) * cos(pitchRad),
		sin(pitchRad),
		sin(yawRad) * cos(pitchRad));
	front = glm::normalize(front);
	// up = worldUp perpendicular a front: continuo em pitch ±90 (sem degenerar)
	glm::vec3 up(
		-sin(pitchRad) * cos(yawRad),
		cos(pitchRad),
		-sin(pitchRad) * sin(yawRad));

	int w = window.width();
	int h = window.height();
	if (h < 1)
		h = 1;
	float aspect = static_cast<float>(w) / static_cast<float>(h);

	glm::mat4 view = glm::lookAt(position, position + front, up);
	glm::mat4 projection = glm::perspective(glm::radians(camera.fovDegrees), aspect, 0.05f, 100.0f);

	shader.use();
	shader.setInt("ourTexture", 0);
	shader.setMat4("view", view);
	shader.setMat4("projection", projection);

	for (std::size_t i = 0; i < scene.meshRenderers.size(); ++i)
	{
		const MeshRenderer& renderer = scene.meshRenderers.at(i);
		const Transform* transform = scene.transforms.get(scene.meshRenderers.ownerAt(i));
		if (!transform || !renderer.mesh || !renderer.visible)
			continue;

		Texture* texture = textures.find(renderer.textureId);
		if (!texture)
		{
			if (this->missingTextureId != renderer.textureId)
			{
				this->missingTextureId = renderer.textureId;
				std::cerr << "Textura id " << renderer.textureId << " não está no catálogo" << std::endl;
			}
			continue;
		}

		glm::mat4 model(1.0f);
		model = glm::translate(model, transform->position);
		if (renderer.billboard)
		{
			// Sprite: gira só em Y para encarar a câmera (estilo Wolfenstein).
			float angle = std::atan2(position.x - transform->position.x, position.z - transform->position.z);
			model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));
		}
		model = glm::scale(model, transform->scale);
		shader.setMat4("model", model);
		setFrame(shader, renderer.frame, renderer.frameCount);
		texture->bind();
		renderer.mesh->draw();
	}

	this->drawViewModel(scene, window, shader, textures, weapons);
}

void RenderSystem::drawViewModel(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
	const std::map<int, WeaponDef>& weapons)
{
	const WeaponInventory* inventory = scene.weapons.get(scene.player);
	if (!inventory || inventory->current == 0)
		return;
	std::map<int, WeaponDef>::const_iterator def = weapons.find(inventory->current);
	if (def == weapons.end())
		return;
	Texture* texture = textures.find(def->second.textureId);
	if (!texture)
		return;

	float w = static_cast<float>(window.width());
	float h = static_cast<float>(window.height());
	// Mesma altura da barra do HUD (13 * escala), para a arma apoiar em cima dela.
	float hudBar = 13.0f * static_cast<float>(std::max(2, window.height() / 200));
	float size = h * 0.75f;
	float x = w * 0.5f + std::sin(inventory->bobTime * 7.0f) * size * 0.04f;
	float y = hudBar + size * 0.5f - size * 0.06f - std::fabs(std::cos(inventory->bobTime * 7.0f)) * size * 0.03f;

	int frame = WeaponIdle;
	if (inventory->reloadTimer > 0.0f)
	{
		frame = WeaponReload;
		y -= size * 0.22f;
	}
	else if (inventory->flashTimer > 0.06f)
		frame = WeaponFire;
	else if (inventory->flashTimer > 0.0f)
		frame = WeaponRecoil;

	glDisable(GL_DEPTH_TEST);
	shader.setMat4("projection", glm::ortho(0.0f, w, 0.0f, h, -1.0f, 1.0f));
	shader.setMat4("view", glm::mat4(1.0f));
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
	model = glm::scale(model, glm::vec3(size, size, 1.0f));
	shader.setMat4("model", model);
	setFrame(shader, frame, WeaponFrameCount);
	texture->bind();
	scene.quadMesh().draw();
	glEnable(GL_DEPTH_TEST);
}
