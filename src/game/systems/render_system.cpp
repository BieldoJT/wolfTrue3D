#include "game/systems/render_system.hpp"
#include "game/sprite_direction.hpp"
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
	// Quadros da folha de arma (quadrados, lado a lado): parada, tiro, recuo e os de recarga, quantos
	// couberem na imagem (largura / altura - 3).
	enum WeaponFrame
	{
		WeaponIdle,
		WeaponFire,
		WeaponRecoil,
		WeaponReloadFirst,
		WeaponMinFrames = 4
	};

	const float VIEWMODEL_SIZE = 0.7f;		// lado do quadro da arma, em fração da altura da tela
	// Ponta do cano nos desenhos (fração do quadro, a partir do canto de cima à esquerda). As armas são
	// desenhadas em 3/4 para a mão direita: o cano aponta para cima e para a esquerda, rumo à mira.
	const float MUZZLE_COL = 48.0f / 128.0f;
	const float MUZZLE_ROW = 24.0f / 128.0f;
	const float MUZZLE_HEIGHT = 0.40f;		// ponta do cano a 40% da altura (a mira fica em 50%)
	const float MUZZLE_SIDE = 0.07f;		// e deslocada para o lado da mão, em fração da altura

	float smooth(float t)
	{
		if (t < 0.0f)
			t = 0.0f;
		if (t > 1.0f)
			t = 1.0f;
		return t * t * (3.0f - 2.0f * t);
	}

	void setFrame(Shader& shader, int frame, int frameCount, int row = 0, int rows = 1)
	{
		if (frameCount < 1)
			frameCount = 1;
		if (rows < 1)
			rows = 1;
		float w = 1.0f / static_cast<float>(frameCount);
		float h = 1.0f / static_cast<float>(rows);
		// O stb vira a imagem: a linha 0 (em cima no arquivo) fica no alto da textura.
		shader.setVec4("uvRect", static_cast<float>(frame) * w, static_cast<float>(rows - 1 - row) * h, w, h);
	}
}

RenderSystem::RenderSystem()
	: missingTextureId(-1)
{}

void RenderSystem::draw(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
	const std::map<int, WeaponDef>& weapons, bool leftHanded)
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
		int rows = renderer.rows > 1 ? renderer.rows : 1;
		int columns = renderer.frameCount;
		if (columns <= 0)
		{
			// Quadros quadrados: colunas = largura / (altura / linhas).
			int side = texture->height() / rows;
			columns = side > 0 ? texture->width() / side : 1;
		}
		int frame = renderer.frame;
		if (frame >= columns)
		{
			if (this->warnedSheets.insert(renderer.textureId).second)
				std::cerr << "Textura id " << renderer.textureId << ": folha com " << columns
					<< " quadros, mas o catálogo pede o quadro " << frame << " (veja docs/05-assets.md)" << std::endl;
			frame = columns > 0 ? columns - 1 : 0;
		}
		int row = spriteDirection(renderer.facing, transform->position.x, transform->position.z,
			position.x, position.z, rows);
		setFrame(shader, frame, columns, row, rows);
		shader.setBool("clampToRect", renderer.billboard || renderer.frameCount > 1);
		texture->bind();
		renderer.mesh->draw();
	}

	this->drawViewModel(scene, window, shader, textures, weapons, leftHanded);
}

void RenderSystem::drawViewModel(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
	const std::map<int, WeaponDef>& weapons, bool leftHanded)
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
	// O número de quadros sai da própria imagem; folha fora do formato vira quadro único (avisa uma vez).
	int frameCount = texture->height() > 0 ? texture->width() / texture->height() : 0;
	bool validSheet = frameCount >= WeaponMinFrames && texture->width() % texture->height() == 0;
	if (!validSheet)
	{
		if (this->warnedSheets.insert(def->second.textureId).second)
			std::cerr << "aviso: folha da arma '" << def->second.name << "' (textura " << def->second.textureId
				<< ") deveria ter quadros quadrados lado a lado, pelo menos " << WeaponMinFrames
				<< "; usando a imagem inteira" << std::endl;
		frameCount = 1;
	}
	int reloadFrames = frameCount - WeaponReloadFirst;

	float w = static_cast<float>(window.width());
	float h = static_cast<float>(window.height());
	float size = h * VIEWMODEL_SIZE;
	// Parada: ponta do cano um pouco abaixo e ao lado da mira, para não cobrir o alvo. As contas são
	// feitas para a mão direita; na esquerda o resultado é espelhado no fim.
	float x = w * 0.5f + h * MUZZLE_SIDE + size * (0.5f - MUZZLE_COL);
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
		// Recarga: quadros próprios de cada arma, divididos pelo tempo de recarga. O movimento (inclinar,
		// erguer a arma para o pente aparecer) já está no desenho.
		float t = 1.0f - inventory->reloadTimer / inventory->reloadTotal;
		int step = static_cast<int>(t * reloadFrames);
		if (step > reloadFrames - 1)
			step = reloadFrames - 1;
		frame = WeaponReloadFirst + step;
	}
	else if (inventory->flashTimer > 0.06f)
		frame = WeaponFire;
	else if (inventory->flashTimer > 0.0f)
		frame = WeaponRecoil;

	// Mão esquerda: espelha a posição em torno do centro da tela e o desenho (escala X negativa; não há
	// descarte de faces, então o quad invertido aparece normalmente).
	float scaleX = size;
	if (leftHanded)
	{
		x = w - x;
		scaleX = -size;
	}

	glDisable(GL_DEPTH_TEST);
	shader.setMat4("projection", glm::ortho(0.0f, w, 0.0f, h, -1.0f, 1.0f));
	shader.setMat4("view", glm::mat4(1.0f));
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(x, y, 0.0f));
	model = glm::scale(model, glm::vec3(scaleX, size, 1.0f));
	shader.setMat4("model", model);
	if (!validSheet)
		frame = 0;
	setFrame(shader, frame, frameCount);
	shader.setBool("clampToRect", true);
	texture->bind();
	scene.quadMesh().draw();
	glEnable(GL_DEPTH_TEST);
}
