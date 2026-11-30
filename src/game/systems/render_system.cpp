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
	// Quadros da folha de arma (512x64): parada, tiro, recuo, recarga 1-5.
	enum WeaponFrame
	{
		WeaponIdle,
		WeaponFire,
		WeaponRecoil,
		WeaponReloadFirst,
		WeaponReloadFrames = 5,
		WeaponFrameCount = 8
	};

	const float VIEWMODEL_SIZE = 0.7f;		// lado do quadro da arma, em fração da altura da tela
	const float MUZZLE_ROW = 20.0f / 64.0f;	// ponta do cano nos desenhos: linha 20 de 64 do quadro
	const float MUZZLE_HEIGHT = 0.40f;		// ponta do cano a 40% da altura (a mira fica em 50%)

	float smooth(float t)
	{
		if (t < 0.0f)
			t = 0.0f;
		if (t > 1.0f)
			t = 1.0f;
		return t * t * (3.0f - 2.0f * t);
	}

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
		shader.setBool("clampToRect", renderer.billboard || renderer.frameCount > 1);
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
	float size = h * VIEWMODEL_SIZE;
	// Parada: ponta do cano um pouco abaixo da mira, para não cobrir o alvo.
	float x = w * 0.5f;
	float y = h * MUZZLE_HEIGHT - size * (0.5f - MUZZLE_ROW);

	// Balanço ao andar; ao parar, moveBlend cai devagar e a arma volta ao centro com suavidade.
	float sway = smooth(inventory->moveBlend);
	x += std::sin(inventory->bobTime * 7.0f) * size * 0.04f * sway;
	y -= std::fabs(std::cos(inventory->bobTime * 7.0f)) * size * 0.03f * sway;

	int frame = WeaponIdle;
	if (inventory->switchTimer > 0.0f)
	{
		// Troca: a arma atual desce (1ª metade) e a nova sobe (2ª metade).
		float half = WeaponInventory::switchTime() * 0.5f;
		float down = inventory->switchTimer > half
			? 1.0f - (inventory->switchTimer - half) / half
			: inventory->switchTimer / half;
		y -= size * 0.75f * smooth(down);
	}
	else if (inventory->reloadTimer > 0.0f && inventory->reloadTotal > 0.0f)
	{
		// Recarga: 5 quadros próprios de cada arma, divididos pelo tempo de recarga. A arma sobe um pouco
		// (e volta no fim) para o pente e as mãos, que ficam na parte de baixo do desenho, aparecerem.
		float t = 1.0f - inventory->reloadTimer / inventory->reloadTotal;
		int step = static_cast<int>(t * WeaponReloadFrames);
		if (step > WeaponReloadFrames - 1)
			step = WeaponReloadFrames - 1;
		frame = WeaponReloadFirst + step;
		y += std::sin(t * 3.14159265f) * size * 0.18f;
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
	shader.setBool("clampToRect", true);
	texture->bind();
	scene.quadMesh().draw();
	glEnable(GL_DEPTH_TEST);
}
