#ifndef GAME_RENDER_SYSTEM_HPP
# define GAME_RENDER_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>

class Scene;
class Window;
class Shader;
class TextureCatalog;

class RenderSystem
{
	private:
		int missingTextureId;

		void drawViewModel(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
			const std::map<int, WeaponDef>& weapons);

	public:
		RenderSystem();
		// Mundo (paredes, portas, sprites) e, por cima, a arma na mão do jogador.
		void draw(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
			const std::map<int, WeaponDef>& weapons);
};

#endif
