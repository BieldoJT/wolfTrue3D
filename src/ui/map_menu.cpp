#include "ui/map_menu.hpp"
#include "ui/pixel_text.hpp"
#include "map/map_files.hpp"
#include "map/map_messages.hpp"
#include "map/map_parser.hpp"
#include "platform/input.hpp"
#include "platform/window.hpp"

#include <glad/glad.h>
#include <algorithm>

namespace
{
	const int ROWS = 6;	// linhas visíveis da lista

	struct Box
	{
		int x, y, w, h;

		bool contains(int px, int py) const
		{
			return px >= x && px < x + w && py >= y && py < y + h;
		}
	};

	// Medidas em unidades de "s" (tamanho de um pixel da fonte), como no menu de opções.
	struct Layout
	{
		int s;
		Box panel;
		Box list;
		int rowH;
		Box playButton, backButton;
		int errorY, hintY;
	};

	Layout layoutFor(int w, int h, bool canGoBack)
	{
		Layout l;
		l.s = std::max(1, std::min(h / 200, w / 245));
		int s = l.s;
		l.panel.w = 224 * s;
		l.panel.h = 194 * s;
		l.panel.x = (w - l.panel.w) / 2;
		l.panel.y = (h - l.panel.h) / 2;
		l.rowH = 21 * s;
		Box list = {l.panel.x + 4 * s, l.panel.y + 26 * s, l.panel.w - 8 * s, ROWS * l.rowH};
		l.list = list;

		int playW = PixelText::textWidth("JOGAR", s) + 10 * s;
		int backW = PixelText::textWidth("VOLTAR", s) + 10 * s;
		int gap = 12 * s;
		int total = canGoBack ? playW + gap + backW : playW;
		int startX = l.panel.x + (l.panel.w - total) / 2;
		int buttonsY = l.list.y + l.list.h + 6 * s;
		Box playButton = {startX, buttonsY, playW, 13 * s};
		Box backButton = {startX + playW + gap, buttonsY, backW, 13 * s};
		l.playButton = playButton;
		l.backButton = backButton;
		l.errorY = buttonsY + 17 * s;
		l.hintY = l.errorY + 10 * s;
		return l;
	}

	// Corta o texto (já em maiúsculas sem acento) para caber na largura, com "..." no fim.
	std::string fit(const std::string& text, int width, int s)
	{
		if (PixelText::textWidth(text.c_str(), s) <= width)
			return text;
		std::string out = text;
		while (!out.empty() && PixelText::textWidth((out + "...").c_str(), s) > width)
			out.erase(out.size() - 1);
		return out + "...";
	}

	void box(const Box& b, float r, float g, float bl, int winH)
	{
		PixelText::rect(b.x, b.y, b.w, b.h, r, g, bl, winH);
	}

	void centeredIn(const char* text, int x, int w, int y, int s, float r, float g, float b, int winH)
	{
		PixelText::text(text, x + (w - PixelText::textWidth(text, s)) / 2, y, s, r, g, b, winH);
	}
}

MapMenu::MapMenu()
	: selected(0), scroll(0), canGoBack(false), onButtons(false)
{}

void MapMenu::open(const std::string& folder, const MapCatalogs& catalogs, bool canGoBack,
	const std::string& current)
{
	this->entries.clear();
	this->selected = 0;
	this->scroll = 0;
	this->canGoBack = canGoBack;
	this->onButtons = false;
	this->chosen.clear();
	this->error.clear();

	std::string prefix = folder;
	if (!prefix.empty() && prefix[prefix.size() - 1] != '/')
		prefix += "/";
	std::vector<std::string> files = MapFiles::listMaps(folder);
	for (std::size_t i = 0; i < files.size(); ++i)
	{
		Entry entry;
		entry.path = prefix + files[i];
		entry.file = files[i];
		MapData map;
		std::vector<MapMessage> messages;
		if (loadMapFile(entry.path, map, messages))
		{
			resolveMapObjects(map, catalogs, messages);
			validateMap(map, catalogs, messages);
		}
		entry.name = map.name;
		entry.errors = 0;
		for (std::size_t m = 0; m < messages.size(); ++m)
			if (messages[m].level == MapMessage::Error)
				++entry.errors;
		if (entry.path == current || entry.file == MapFiles::fileOf(current))
			this->selected = static_cast<int>(this->entries.size());
		this->entries.push_back(entry);
	}
	this->keepVisible(ROWS);
}

const std::string& MapMenu::chosenPath() const
{
	return this->chosen;
}

void MapMenu::setError(const std::string& text)
{
	this->error = text;
}

void MapMenu::keepVisible(int visibleRows)
{
	int count = static_cast<int>(this->entries.size());
	if (this->selected < this->scroll)
		this->scroll = this->selected;
	if (this->selected >= this->scroll + visibleRows)
		this->scroll = this->selected - visibleRows + 1;
	this->scroll = std::max(0, std::min(this->scroll, count - visibleRows));
}

bool MapMenu::choose(int index)
{
	if (index < 0 || index >= static_cast<int>(this->entries.size()))
		return false;
	const Entry& entry = this->entries[static_cast<std::size_t>(index)];
	if (entry.errors > 0)
	{
		this->error = "ESTE MAPA TEM ERROS (VEJA NO MAPCHECK OU NO EDITOR)";
		return false;
	}
	this->chosen = entry.path;
	return true;
}

MapMenu::Action MapMenu::update(const Input& input, const Window& window)
{
	Layout l = layoutFor(window.width(), window.height(), this->canGoBack);
	int mx = input.mouseX * window.width() / std::max(1, window.windowWidth());
	int my = input.mouseY * window.height() / std::max(1, window.windowHeight());
	int count = static_cast<int>(this->entries.size());

	// Teclado
	if (input.menuUp && count > 0)
	{
		this->onButtons = false;
		this->selected = (this->selected + count - 1) % count;
		this->error.clear();
	}
	if (input.menuDown && count > 0)
	{
		this->onButtons = false;
		this->selected = (this->selected + 1) % count;
		this->error.clear();
	}
	if (this->canGoBack && (input.menuLeft || input.menuRight))
		this->onButtons = input.menuRight;
	if (input.confirm)
	{
		if (this->onButtons)
			return Back;
		if (this->choose(this->selected))
			return Play;
	}

	// Roda do mouse rola a lista
	if (input.wheel != 0 && count > ROWS)
		this->scroll = std::max(0, std::min(count - ROWS, this->scroll - input.wheel));
	else
		this->keepVisible(ROWS);

	// Mouse: clique numa linha seleciona; clique na já selecionada joga.
	if (input.mouseClicked)
	{
		if (l.list.contains(mx, my))
		{
			int index = this->scroll + (my - l.list.y) / l.rowH;
			if (index < count)
			{
				this->onButtons = false;
				this->error.clear();
				if (index == this->selected && this->choose(index))
					return Play;
				this->selected = index;
			}
		}
		else if (l.playButton.contains(mx, my))
		{
			this->onButtons = false;
			if (this->choose(this->selected))
				return Play;
		}
		else if (this->canGoBack && l.backButton.contains(mx, my))
			return Back;
	}
	return None;
}

void MapMenu::draw(Window& window)
{
	int w = window.width();
	int h = window.height();
	Layout l = layoutFor(w, h, this->canGoBack);
	int s = l.s;

	glEnable(GL_SCISSOR_TEST);
	PixelText::rect(0, 0, w, h, 0.02f, 0.02f, 0.03f, h);
	box(l.panel, 0.05f, 0.05f, 0.08f, h);
	Box border = {l.panel.x, l.panel.y, l.panel.w, s};
	box(border, 0.35f, 0.37f, 0.42f, h);
	centeredIn("ESCOLHA O MAPA", l.panel.x, l.panel.w, l.panel.y + 7 * s, 2 * s, 1.0f, 1.0f, 1.0f, h);

	int count = static_cast<int>(this->entries.size());
	if (count == 0)
		centeredIn("NENHUM MAPA EM MAPS/", l.list.x, l.list.w, l.list.y + 8 * s, s, 0.7f, 0.7f, 0.75f, h);
	int textW = l.list.w - 8 * s;
	for (int row = 0; row < ROWS && this->scroll + row < count; ++row)
	{
		int index = this->scroll + row;
		const Entry& entry = this->entries[static_cast<std::size_t>(index)];
		int y = l.list.y + row * l.rowH;
		bool isSelected = index == this->selected && !this->onButtons;
		if (index == this->selected)
		{
			Box sel = {l.list.x, y, l.list.w, l.rowH - 2 * s};
			box(sel, isSelected ? 0.16f : 0.11f, isSelected ? 0.17f : 0.12f, isSelected ? 0.25f : 0.17f, h);
			Box mark = {l.list.x, y, s, l.rowH - 2 * s};
			box(mark, 1.0f, 0.8f, 0.25f, h);
		}
		bool broken = entry.errors > 0;
		std::string title = PixelText::fold(entry.name.empty() ? entry.file : entry.name);
		PixelText::text(fit(title, textW, s).c_str(), l.list.x + 4 * s, y + 2 * s, s,
			broken ? 1.0f : 1.0f, broken ? 0.4f : 1.0f, broken ? 0.35f : 1.0f, h);
		std::string file = PixelText::fold(entry.file);
		std::string tag = broken ? "COM ERROS" : "";
		int tagW = tag.empty() ? 0 : PixelText::textWidth(tag.c_str(), s) + 6 * s;
		PixelText::text(fit(file, textW - tagW, s).c_str(), l.list.x + 4 * s, y + 11 * s, s, 0.5f, 0.5f, 0.56f, h);
		if (!tag.empty())
			PixelText::text(tag.c_str(), l.list.x + l.list.w - 4 * s - PixelText::textWidth(tag.c_str(), s),
				y + 11 * s, s, 1.0f, 0.4f, 0.35f, h);
	}
	// Barra de rolagem
	if (count > ROWS)
	{
		int barH = l.list.h * ROWS / count;
		int barY = l.list.y + (l.list.h - barH) * this->scroll / (count - ROWS);
		PixelText::rect(l.list.x + l.list.w + s, barY, s, barH, 0.45f, 0.47f, 0.52f, h);
	}

	// Botões
	bool canPlay = count > 0 && this->entries[static_cast<std::size_t>(this->selected)].errors == 0;
	box(l.playButton, canPlay ? 0.55f : 0.25f, canPlay ? 0.4f : 0.27f, canPlay ? 0.08f : 0.32f, h);
	centeredIn("JOGAR", l.playButton.x, l.playButton.w, l.playButton.y + 3 * s, s, 1.0f, 1.0f, 1.0f, h);
	if (this->canGoBack)
	{
		box(l.backButton, 0.25f, 0.27f, 0.32f, h);
		centeredIn("VOLTAR", l.backButton.x, l.backButton.w, l.backButton.y + 3 * s, s, 1.0f, 1.0f, 1.0f, h);
		const Box& b = this->onButtons ? l.backButton : l.playButton;
		Box line = {b.x, b.y + b.h - s, b.w, s};
		box(line, 1.0f, 1.0f, 1.0f, h);
	}

	if (!this->error.empty())
		centeredIn(fit(PixelText::fold(this->error), l.panel.w - 8 * s, s).c_str(), l.panel.x, l.panel.w, l.errorY, s,
			1.0f, 0.35f, 0.35f, h);
	centeredIn("SETAS ESCOLHEM   ENTER JOGA   ESC SAI", l.panel.x, l.panel.w, l.hintY, s, 0.55f, 0.55f, 0.6f, h);
	glDisable(GL_SCISSOR_TEST);
}
