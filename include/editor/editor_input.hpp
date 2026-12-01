#ifndef EDITOR_INPUT_HPP
# define EDITOR_INPUT_HPP

# include <SDL.h>

# include <string>
# include <vector>

// Entrada do editor (o jogo usa a sua Input). Coordenadas do mouse já em pixels da área de desenho.
class EditorInput
{
	public:
		bool quit;			// pedido de fechar a janela
		int mouseX;
		int mouseY;
		bool leftDown;
		bool rightDown;
		bool middleDown;
		bool leftPressed;	// apertado neste quadro
		bool rightPressed;
		bool middlePressed;
		bool leftReleased;
		bool rightReleased;
		int wheel;			// cliques da roda neste quadro (+ para cima)
		bool ctrl;
		bool shift;
		bool spaceDown;
		SDL_Keycode key;	// tecla apertada neste quadro (0 = nenhuma; repete segurando)
		std::string text;	// texto digitado neste quadro (SDL_TEXTINPUT)
		std::vector<std::string> dropped;	// arquivos soltos na janela neste quadro (SDL_DROPFILE)

		EditorInput();
		// Espera até a próxima entrada (ou timeoutMs) e lê tudo; devolve false se nada aconteceu.
		bool poll(SDL_Window* window, int drawWidth, int drawHeight, int timeoutMs);
		void startText(bool on);	// liga SDL_StartTextInput para campos de texto

	private:
		int rawX;	// última posição em coordenadas de janela
		int rawY;
};

#endif
