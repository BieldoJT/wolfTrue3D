#include "platform/input.hpp"

#include <SDL.h>

namespace
{
	bool isCtrlKey(SDL_Keycode key)
	{
		return key == SDLK_LCTRL || key == SDLK_RCTRL;
	}
}

Input::Input()
	: window(0),
	  quit(false),
	  moveForward(false),
	  moveBack(false),
	  moveLeft(false),
	  moveRight(false),
	  mouseDeltaX(0.0f),
	  mouseDeltaY(0.0f),
	  mouseCaptured(false),
	  mouseX(0),
	  mouseY(0),
	  mouseDown(false),
	  menuLeft(false),
	  menuRight(false),
	  menuUp(false),
	  menuDown(false),
	  mouseClicked(false),
	  reload(false),
	  weaponSlot(0),
	  use(false),
	  confirm(false),
	  mapsKey(false),
	  wheel(0)
{}

void Input::attachWindow(SDL_Window* window)
{
	this->window = window;
}

// Modo relativo nativo do SDL: o cursor fica preso e escondido e o mouse
// entrega deltas ilimitados, sem depender da borda da janela.
void Input::applyRelativeMode()
{
	SDL_SetRelativeMouseMode(SDL_TRUE);
	SDL_GetRelativeMouseState(0, 0);
}

void Input::captureMouse(bool capture)
{
	this->mouseCaptured = capture;
	this->mouseDeltaX = 0.0f;
	this->mouseDeltaY = 0.0f;
	if (capture)
		this->applyRelativeMode();
	else
	{
		SDL_SetRelativeMouseMode(SDL_FALSE);
		SDL_ShowCursor(SDL_ENABLE);
		SDL_GetMouseState(&this->mouseX, &this->mouseY);
	}
}

void Input::poll()
{
	this->mouseDeltaX = 0.0f;
	this->mouseDeltaY = 0.0f;
	this->menuLeft = false;
	this->menuRight = false;
	this->menuUp = false;
	this->menuDown = false;
	this->mouseClicked = false;
	this->reload = false;
	this->weaponSlot = 0;
	this->use = false;
	this->confirm = false;
	this->mapsKey = false;
	this->wheel = 0;

	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		if (event.type == SDL_QUIT)
			this->quit = true;
		else if (event.type == SDL_WINDOWEVENT
			&& event.window.event == SDL_WINDOWEVENT_FOCUS_GAINED
			&& this->mouseCaptured)
			this->applyRelativeMode();
		else if (event.type == SDL_KEYDOWN && event.key.repeat == 0
			&& event.key.keysym.sym == SDLK_ESCAPE)
			this->quit = true;
		else if (event.type == SDL_KEYDOWN)
		{
			SDL_Keycode key = event.key.keysym.sym;
			if (isCtrlKey(key) && event.key.repeat == 0)
				this->captureMouse(!this->mouseCaptured);
			else if ((key == SDLK_e || key == SDLK_SPACE) && event.key.repeat == 0)
				this->use = true;
			else if (key == SDLK_r && event.key.repeat == 0)
				this->reload = true;
			else if (key >= SDLK_1 && key <= SDLK_9 && event.key.repeat == 0)
				this->weaponSlot = static_cast<int>(key - SDLK_0);
			else if ((key == SDLK_RETURN || key == SDLK_KP_ENTER) && event.key.repeat == 0)
				this->confirm = true;
			else if (key == SDLK_m && event.key.repeat == 0)
				this->mapsKey = true;
			else if (key == SDLK_LEFT)
				this->menuLeft = true;
			else if (key == SDLK_RIGHT)
				this->menuRight = true;
			else if (key == SDLK_UP)
				this->menuUp = true;
			else if (key == SDLK_DOWN)
				this->menuDown = true;
		}
		else if (event.type == SDL_MOUSEMOTION)
		{
			if (this->mouseCaptured)
			{
				this->mouseDeltaX += static_cast<float>(event.motion.xrel);
				this->mouseDeltaY += static_cast<float>(event.motion.yrel);
			}
			else
			{
				this->mouseX = event.motion.x;
				this->mouseY = event.motion.y;
			}
		}
		else if (event.type == SDL_MOUSEBUTTONDOWN && event.button.button == SDL_BUTTON_LEFT)
		{
			this->mouseDown = true;
			this->mouseClicked = true;
			this->mouseX = event.button.x;
			this->mouseY = event.button.y;
		}
		else if (event.type == SDL_MOUSEBUTTONUP && event.button.button == SDL_BUTTON_LEFT)
			this->mouseDown = false;
		else if (event.type == SDL_MOUSEWHEEL)
			this->wheel += event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -event.wheel.y : event.wheel.y;
	}

	const Uint8* keys = SDL_GetKeyboardState(0);
	this->moveForward = keys[SDL_SCANCODE_W] != 0;
	this->moveBack = keys[SDL_SCANCODE_S] != 0;
	this->moveLeft = keys[SDL_SCANCODE_A] != 0;
	this->moveRight = keys[SDL_SCANCODE_D] != 0;
}
