#ifndef APP_APP_HPP
# define APP_APP_HPP

# include "app/settings.hpp"
# include "platform/window.hpp"
# include "platform/input.hpp"
# include "platform/audio.hpp"
# include "render/shader.hpp"
# include "render/texture.hpp"
# include "game/player_loadout.hpp"
# include "game/scene.hpp"
# include "game/systems/camera_system.hpp"
# include "game/systems/door_system.hpp"
# include "game/systems/enemy_system.hpp"
# include "game/systems/history_system.hpp"
# include "game/systems/interaction_system.hpp"
# include "game/systems/map_build_system.hpp"
# include "game/systems/pickup_system.hpp"
# include "game/systems/render_system.hpp"
# include "game/systems/weapon_system.hpp"
# include "map/catalog.hpp"
# include "ui/hud.hpp"
# include "ui/map_menu.hpp"
# include "ui/options_menu.hpp"

# include <map>
# include <string>

class App
{
	private:
		Settings settings;	// antes de window: a janela nasce com a resolução/modo salvos
		Window window;
		Audio audio;	// depois da janela: o SDL já está iniciado
		Input input;
		TextureCatalog textures;
		std::map<char, ItemDef> items;
		std::map<char, EnemyDef> enemyDefs;
		std::map<int, WeaponDef> weaponDefs;
		Shader shader;
		Scene scene;
		MapBuildSystem mapBuild;
		CameraSystem cameraSystem;
		InteractionSystem interactionSystem;
		WeaponSystem weaponSystem;
		EnemySystem enemySystem;
		HistorySystem historySystem;
		DoorSystem doorSystem;
		PickupSystem pickupSystem;
		RenderSystem renderSystem;
		OptionsMenu optionsMenu;
		MapMenu mapMenu;
		Hud hud;
		std::string firstMapPath;
		std::string currentMapPath;
		std::string nextMapPath;	// "next" do mapa atual (vazio = fim do jogo)
		PlayerLoadout levelStart;	// como o jogador entrou na fase (volta para cá ao morrer)
		bool menuOpen;
		bool gameOver;
		bool dead;
		bool choosingMap;		// menu de seleção de mapas na tela
		bool mapMenuFromOptions;	// VOLTAR do menu de mapas reabre as opções

		void loadCatalogs();
		PlayerLoadout initialLoadout() const;
		PlayerLoadout currentLoadout();
		// Lê, valida e monta um mapa com o loadout dado (a chave sempre zera).
		bool loadLevel(const std::string& mapPath, const PlayerLoadout& loadout);
		void finishLevel();
		// Menu de opções (Ctrl): abre/fecha junto com a captura do mouse.
		void updateMenu();
		void drawMenu();
		void drawHud();
		// Toca os sons pedidos pelos sistemas neste quadro (ouvinte = câmera do jogador) e esvazia a lista.
		void playSounds();
		// Menu de seleção de mapas: abre (from: de onde veio) e trata a escolha.
		void openMapMenu(bool fromOptions);
		void updateMapMenu();

	public:
		// mapPath vazio: começa no menu de seleção de mapas.
		App(const std::string& mapPath);
		void run();
};

#endif
