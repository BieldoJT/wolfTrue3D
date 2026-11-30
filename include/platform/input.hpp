#ifndef PLATFORM_INPUT_HPP
# define PLATFORM_INPUT_HPP

struct SDL_Window;

class Input
{
	private:
		SDL_Window* window;

		void applyRelativeMode();

	public:
		bool quit;
		bool moveForward;
		bool moveBack;
		bool moveLeft;
		bool moveRight;
		float mouseDeltaX;
		float mouseDeltaY;
		bool mouseCaptured;
		int mouseX;
		int mouseY;
		bool mouseDown;
		bool menuLeft;
		bool menuRight;
		bool menuUp;
		bool menuDown;
		bool mouseClicked;	// botão esquerdo apertado neste quadro
		bool reload;		// R, só no quadro em que foi apertado
		int weaponSlot;		// 1-9 apertado neste quadro (0 = nenhum)
		bool use;		// E ou espaço, só no quadro em que foi apertado
		bool confirm;	// Enter, só no quadro em que foi apertado
		bool mapsKey;	// M, só no quadro em que foi apertado (menu de mapas nas telas de fim e morte)
		int wheel;		// roda do mouse neste quadro (+ para cima)

		Input();

		void attachWindow(SDL_Window* window);
		void captureMouse(bool capture);
		void poll();
};

#endif
