#ifndef GAME_RENDER_SYSTEM_HPP
# define GAME_RENDER_SYSTEM_HPP

# include "map/catalog.hpp"

# include <map>
# include <set>

class Scene;
class Window;
class Shader;
class TextureCatalog;

class RenderSystem
{
	private:
		int missingTextureId;
		std::set<int> warnedSheets;	// folhas de arma ou de inimigo fora do formato, já avisadas

		void drawViewModel(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
			const std::map<int, WeaponDef>& weapons, bool leftHanded);

	public:
		RenderSystem();
		// Mundo (paredes, portas, sprites) e, por cima, a arma na mão do jogador (direita ou esquerda).
		void draw(Scene& scene, Window& window, Shader& shader, TextureCatalog& textures,
			const std::map<int, WeaponDef>& weapons, bool leftHanded);
};

#endif
