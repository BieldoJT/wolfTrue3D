#ifndef UI_OPTIONS_MENU_HPP
# define UI_OPTIONS_MENU_HPP

# include "platform/window.hpp"

# include <string>
# include <vector>

class Input;
struct Settings;

// Menu de opções (Ctrl): sensibilidade do mouse, volume, resolução, modo de tela e lado da arma, e o botão MAPAS.
// Sensibilidade, volume e lado da arma valem na hora; resolução e modo só ao APLICAR.
// Desenhado com PixelText (scissor + glClear), sem shader nem fonte externa.
class OptionsMenu
{
	public:
		enum Action
		{
			None,
			Save,		// algo mudou: gravar settings.txt
			Close,		// VOLTAR: fechar o menu (e gravar)
			Maps		// MAPAS: abrir o menu de seleção de mapas
		};

		static const float MIN_SENSITIVITY;
		static const float MAX_SENSITIVITY;

		OptionsMenu();
		// Chame ao abrir o menu: copia as opções atuais para as pendentes.
		void open(const Window& window, const Settings& settings);
		Action update(const Input& input, Window& window, Settings& settings);
		void draw(Window& window, const Settings& settings);

	private:
		enum Row
		{
			RowSensitivity,
			RowVolume,
			RowResolution,
			RowMode,
			RowHand,
			RowButtons,
			RowCount
		};

		int selectedRow;
		int selectedButton;		// 0 APLICAR, 1 MAPAS, 2 VOLTAR
		int dragging;	// linha do slider sendo arrastado (RowSensitivity ou RowVolume), -1 = nenhum
		std::vector<Resolution> resolutions;
		int resolutionIndex;
		DisplayMode pendingMode;
		std::string status;

		void changeResolution(int delta);
		void changeMode(int delta);
		bool apply(Window& window, Settings& settings);
};

#endif
