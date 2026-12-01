#include "editor/editor_ui.hpp"
#include "editor/editor_input.hpp"
#include "render/shader.hpp"
#include "render/texture.hpp"
#include "ui/pixel_text.hpp"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>

bool UiRect::contains(int px, int py) const
{
	return px >= this->x && px < this->x + this->w && py >= this->y && py < this->y + this->h;
}

UiRect UiRect::inset(int d) const
{
	UiRect r = {this->x + d, this->y + d, this->w - 2 * d, this->h - 2 * d};
	return r;
}

EditorUi::EditorUi(Shader& shader, TextureCatalog& textures)
	: shader(shader), textures(textures), input(0), winW(1), winH(1), enabled(true), clipping(false)
{
	Mesh::uploadQuad(this->quad);
	UiRect none = {0, 0, 0, 0};
	this->clipArea = none;
}

void EditorUi::beginFrame(int width, int height, const EditorInput& in)
{
	this->winW = width;
	this->winH = height;
	this->input = &in;
	this->enabled = true;
	this->clipping = false;
	glViewport(0, 0, width, height);
	glDisable(GL_DEPTH_TEST);
	glEnable(GL_SCISSOR_TEST);
	UiRect all = {0, 0, width, height};
	this->fill(all, UiColors::BACKGROUND);
}

void EditorUi::endFrame()
{
	glDisable(GL_SCISSOR_TEST);
}

void EditorUi::setInputEnabled(bool on)
{
	this->enabled = on;
}

bool EditorUi::inputEnabled() const
{
	return this->enabled;
}

void EditorUi::clip(const UiRect& area)
{
	this->clipping = true;
	this->clipArea = area;
}

void EditorUi::noClip()
{
	this->clipping = false;
}

bool EditorUi::visible(UiRect& area) const
{
	if (!this->clipping)
		return area.w > 0 && area.h > 0;
	int x0 = std::max(area.x, this->clipArea.x);
	int y0 = std::max(area.y, this->clipArea.y);
	int x1 = std::min(area.x + area.w, this->clipArea.x + this->clipArea.w);
	int y1 = std::min(area.y + area.h, this->clipArea.y + this->clipArea.h);
	area.x = x0;
	area.y = y0;
	area.w = x1 - x0;
	area.h = y1 - y0;
	return area.w > 0 && area.h > 0;
}

void EditorUi::fill(const UiRect& area, UiColor color)
{
	UiRect r = area;
	if (this->visible(r))
		PixelText::rect(r.x, r.y, r.w, r.h, color.r, color.g, color.b, this->winH);
}

void EditorUi::outline(const UiRect& area, UiColor color, int t)
{
	UiRect top = {area.x, area.y, area.w, t};
	UiRect bottom = {area.x, area.y + area.h - t, area.w, t};
	UiRect left = {area.x, area.y, t, area.h};
	UiRect right = {area.x + area.w - t, area.y, t, area.h};
	this->fill(top, color);
	this->fill(bottom, color);
	this->fill(left, color);
	this->fill(right, color);
}

int EditorUi::textWidth(const std::string& value, int scale) const
{
	return PixelText::textWidth(PixelText::fold(value).c_str(), scale);
}

void EditorUi::text(const std::string& value, int x, int y, UiColor color, int maxWidth, int scale)
{
	std::string shown = PixelText::fold(value);
	if (maxWidth > 0 && PixelText::textWidth(shown.c_str(), scale) > maxWidth)
	{
		while (!shown.empty() && PixelText::textWidth((shown + "...").c_str(), scale) > maxWidth)
			shown.erase(shown.size() - 1);
		shown += "...";
	}
	if (this->clipping)
	{
		// Texto inteiro dentro do recorte ou nada (a fonte desenha pixel a pixel, sem recorte próprio).
		UiRect box = {x, y, PixelText::textWidth(shown.c_str(), scale), 7 * scale};
		if (box.y < this->clipArea.y || box.y + box.h > this->clipArea.y + this->clipArea.h)
			return;
	}
	PixelText::text(shown.c_str(), x, y, scale, color.r, color.g, color.b, this->winH);
}

bool EditorUi::hover(const UiRect& area) const
{
	if (!this->enabled || !this->input)
		return false;
	if (this->clipping && !this->clipArea.contains(this->input->mouseX, this->input->mouseY))
		return false;
	return area.contains(this->input->mouseX, this->input->mouseY);
}

bool EditorUi::clicked(const UiRect& area) const
{
	return this->input && this->input->leftPressed && this->hover(area);
}

bool EditorUi::rightClicked(const UiRect& area) const
{
	return this->input && this->input->rightPressed && this->hover(area);
}

bool EditorUi::button(const UiRect& area, const std::string& label, bool active, bool on)
{
	bool over = on && this->hover(area);
	UiColor color = active ? UiColors::ACTIVE : (over ? UiColors::BUTTON_HOVER : UiColors::BUTTON);
	this->fill(area, color);
	int w = this->textWidth(label);
	UiColor ink = on ? (active ? UiColors::PANEL_DARK : UiColors::TEXT) : UiColors::TEXT_DIM;
	this->text(label, area.x + std::max(4, (area.w - w) / 2), area.y + (area.h - 7 * TEXT) / 2, ink, area.w - 8);
	return on && this->clicked(area);
}

void EditorUi::texture(int textureId, int frame, int frames, const UiRect& area, int row, int rows)
{
	this->texture(this->textures.find(textureId), frame, frames, area, row, rows);
}

void EditorUi::texture(const Texture* texture, int frame, int frames, const UiRect& area, int row, int rows)
{
	UiRect r = area;
	if (!texture || !this->visible(r))
		return;
	// Recorte pelo scissor; posição em projeção com y para cima (a imagem já vem virada pelo stb).
	glScissor(r.x, this->winH - r.y - r.h, r.w, r.h);
	this->shader.use();
	this->shader.setMat4("projection", glm::ortho(0.0f, static_cast<float>(this->winW), 0.0f,
		static_cast<float>(this->winH), -1.0f, 1.0f));
	this->shader.setMat4("view", glm::mat4(1.0f));
	float cx = static_cast<float>(area.x) + area.w * 0.5f;
	float cy = static_cast<float>(this->winH) - (static_cast<float>(area.y) + area.h * 0.5f);
	glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(cx, cy, 0.0f));
	model = glm::scale(model, glm::vec3(static_cast<float>(area.w), static_cast<float>(area.h), 1.0f));
	this->shader.setMat4("model", model);
	if (rows < 1)
		rows = 1;
	if (frames < 1)
	{
		int side = texture->height() / rows;
		frames = side > 0 ? texture->width() / side : 1;
		if (frames < 1)
			frames = 1;
	}
	float fw = 1.0f / static_cast<float>(frames);
	float fh = 1.0f / static_cast<float>(rows);
	// O stb vira a imagem: a linha 0 (em cima no arquivo) fica no alto da textura.
	this->shader.setVec4("uvRect", static_cast<float>(frame) * fw, static_cast<float>(rows - 1 - row) * fh, fw, fh);
	this->shader.setBool("clampToRect", frames > 1 || rows > 1);
	texture->bind();
	this->quad.draw();
}

int EditorUi::width() const
{
	return this->winW;
}

int EditorUi::height() const
{
	return this->winH;
}
