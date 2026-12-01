#ifndef EDITOR_UI_HPP
# define EDITOR_UI_HPP

# include "render/mesh.hpp"

# include <string>

class Shader;
class Texture;
class TextureCatalog;
class EditorInput;

struct UiColor
{
	float r, g, b;
};

struct UiRect
{
	int x, y, w, h;

	bool contains(int px, int py) const;
	UiRect inset(int d) const;
};

// Widgets de modo imediato do editor, desenhados com PixelText (scissor + glClear) e, para as
// miniaturas, com o shader do jogo num quad em projeção ortográfica.
// Coordenadas em pixels a partir do canto de cima à esquerda.
class EditorUi
{
	public:
		static const int TEXT = 2;	// escala padrão da fonte 5x7
		static const int LINE = 18;	// altura de uma linha de texto na escala padrão

		EditorUi(Shader& shader, TextureCatalog& textures);

		void beginFrame(int width, int height, const EditorInput& input);
		void endFrame();
		// Com diálogo aberto, o que está atrás é desenhado mas não reage ao mouse.
		void setInputEnabled(bool enabled);
		bool inputEnabled() const;

		// Recorte: o que for desenhado fora dele some (grade e listas roláveis).
		void clip(const UiRect& area);
		void noClip();

		void fill(const UiRect& area, UiColor color);
		void outline(const UiRect& area, UiColor color, int thickness);
		// Texto com PixelText::fold (maiúsculas sem acento). Corta com "..." se passar de maxWidth (> 0).
		void text(const std::string& value, int x, int y, UiColor color, int maxWidth = 0, int scale = TEXT);
		int textWidth(const std::string& value, int scale = TEXT) const;

		bool hover(const UiRect& area) const;
		bool clicked(const UiRect& area) const;			// botão esquerdo apertado dentro
		bool rightClicked(const UiRect& area) const;
		// Botão com texto centralizado; "active" pinta como selecionado. Devolve true no clique.
		bool button(const UiRect& area, const std::string& label, bool active = false, bool enabled = true);
		// Quadro "frame" de uma folha com "frames" quadros lado a lado (e "rows" linhas; usa a linha "row"),
		// esticado em "area". frames = 0: quadros quadrados, contados pelo tamanho da textura.
		void texture(int textureId, int frame, int frames, const UiRect& area, int row = 0, int rows = 1);
		void texture(const Texture* texture, int frame, int frames, const UiRect& area,
			int row = 0, int rows = 1);	// imagem fora do catálogo

		int width() const;
		int height() const;

	private:
		Shader& shader;
		TextureCatalog& textures;
		Mesh quad;
		const EditorInput* input;
		int winW;
		int winH;
		bool enabled;
		bool clipping;
		UiRect clipArea;

		bool visible(UiRect& area) const;	// recorta "area" pelo clip; false se sobrar nada
};

namespace UiColors
{
	const UiColor BACKGROUND = {0.09f, 0.10f, 0.12f};
	const UiColor PANEL = {0.13f, 0.14f, 0.17f};
	const UiColor PANEL_DARK = {0.07f, 0.07f, 0.09f};
	const UiColor BUTTON = {0.22f, 0.24f, 0.29f};
	const UiColor BUTTON_HOVER = {0.30f, 0.33f, 0.40f};
	const UiColor ACTIVE = {0.85f, 0.55f, 0.12f};
	const UiColor TEXT = {0.88f, 0.89f, 0.92f};
	const UiColor TEXT_DIM = {0.55f, 0.57f, 0.63f};
	const UiColor ERROR = {1.0f, 0.38f, 0.35f};
	const UiColor WARNING = {1.0f, 0.82f, 0.30f};
	const UiColor OK = {0.45f, 0.95f, 0.55f};
	const UiColor GRID_LINE = {0.20f, 0.22f, 0.26f};
	const UiColor EMPTY = {0.16f, 0.17f, 0.19f};
}

#endif
