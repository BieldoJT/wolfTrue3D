#ifndef UI_MAP_MENU_HPP
# define UI_MAP_MENU_HPP

# include "map/map_validator.hpp"

# include <string>
# include <vector>

class Input;
class Window;

// Menu de seleção de mapas: lista os mapas de uma pasta (maps/) pelo nome, marca os que têm erro
// e devolve o escolhido. Aparece ao abrir o jogo sem argumento, pelo botão MAPAS das opções
// e pela tecla M nas telas de fim e de morte. Desenhado com PixelText, como o menu de opções.
class MapMenu
{
	public:
		enum Action
		{
			None,
			Back,	// VOLTAR (só quando veio de dentro da partida)
			Play	// jogar chosenPath()
		};

		MapMenu();
		// Lê e valida os mapas da pasta. canGoBack mostra o botão VOLTAR.
		void open(const std::string& folder, const MapCatalogs& catalogs, bool canGoBack,
			const std::string& current);
		Action update(const Input& input, const Window& window);
		void draw(Window& window);
		const std::string& chosenPath() const;
		// Mensagem em vermelho embaixo da lista (ex.: o mapa não carregou).
		void setError(const std::string& text);

	private:
		struct Entry
		{
			std::string path;
			std::string file;
			std::string name;	// "name" do mapa (vazio = usa o arquivo)
			int errors;			// erros de leitura/validação (> 0 não pode jogar)
		};

		std::vector<Entry> entries;
		int selected;
		int scroll;
		bool canGoBack;
		bool onButtons;		// teclado no botão VOLTAR
		std::string chosen;
		std::string error;

		void keepVisible(int visibleRows);
		bool choose(int index);
};

#endif
