#include "editor/editor_input.hpp"

EditorInput::EditorInput()
	: quit(false), mouseX(0), mouseY(0), leftDown(false), rightDown(false), middleDown(false),
	  leftPressed(false), rightPressed(false), middlePressed(false), leftReleased(false), rightReleased(false),
	  wheel(0), ctrl(false), shift(false), spaceDown(false), key(0), rawX(0), rawY(0)
{}

void EditorInput::startText(bool on)
{
	if (on && !SDL_IsTextInputActive())
		SDL_StartTextInput();
	else if (!on && SDL_IsTextInputActive())
		SDL_StopTextInput();
}

bool EditorInput::poll(SDL_Window* window, int drawWidth, int drawHeight, int timeoutMs)
{
	this->leftPressed = false;
	this->rightPressed = false;
	this->middlePressed = false;
	this->leftReleased = false;
	this->rightReleased = false;
	this->wheel = 0;
	this->key = 0;
	this->text.clear();
	this->dropped.clear();

	// Editor só redesenha quando algo acontece: espera o primeiro evento e esvazia a fila.
	SDL_Event event;
	bool any = false;
	if (SDL_WaitEventTimeout(&event, timeoutMs))
	{
		do
		{
			any = true;
			switch (event.type)
			{
				case SDL_QUIT:
					this->quit = true;
					break;
				case SDL_MOUSEMOTION:
					this->rawX = event.motion.x;
					this->rawY = event.motion.y;
					break;
				case SDL_MOUSEBUTTONDOWN:
				case SDL_MOUSEBUTTONUP:
				{
					bool down = event.type == SDL_MOUSEBUTTONDOWN;
					this->rawX = event.button.x;
					this->rawY = event.button.y;
					if (event.button.button == SDL_BUTTON_LEFT)
					{
						this->leftDown = down;
						if (down) this->leftPressed = true; else this->leftReleased = true;
					}
					else if (event.button.button == SDL_BUTTON_RIGHT)
					{
						this->rightDown = down;
						if (down) this->rightPressed = true; else this->rightReleased = true;
					}
					else if (event.button.button == SDL_BUTTON_MIDDLE)
					{
						this->middleDown = down;
						if (down) this->middlePressed = true;
					}
					break;
				}
				case SDL_MOUSEWHEEL:
					this->wheel += event.wheel.y;
					break;
				case SDL_KEYDOWN:
					this->key = event.key.keysym.sym;
					if (this->key == SDLK_SPACE)
						this->spaceDown = true;
					break;
				case SDL_KEYUP:
					if (event.key.keysym.sym == SDLK_SPACE)
						this->spaceDown = false;
					break;
				case SDL_TEXTINPUT:
					this->text += event.text.text;
					break;
				case SDL_DROPFILE:
					if (event.drop.file)
					{
						this->dropped.push_back(event.drop.file);
						SDL_free(event.drop.file);
					}
					break;
				default:
					break;
			}
		} while (SDL_PollEvent(&event));
	}
	SDL_Keymod mod = SDL_GetModState();
	this->ctrl = (mod & KMOD_CTRL) != 0;
	this->shift = (mod & KMOD_SHIFT) != 0;

	// Mouse vem em coordenadas de janela; o desenho é em pixels (telas HiDPI).
	int ww = 1;
	int wh = 1;
	SDL_GetWindowSize(window, &ww, &wh);
	if (ww > 0 && wh > 0)
	{
		this->mouseX = this->rawX * drawWidth / ww;
		this->mouseY = this->rawY * drawHeight / wh;
	}
	return any;
}
