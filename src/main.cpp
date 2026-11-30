#include "app/app.hpp"

#include <iostream>
#include <exception>
#include <string>

// Assinatura completa: no Windows o SDL renomeia main para SDL_main.
int main(int argc, char** argv)
{
	try
	{
		// Sem argumento o jogo abre no menu de seleção de mapas.
		const std::string mapPath = (argc > 1) ? argv[1] : std::string();
		App app(mapPath);
		app.run();
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}
	return 0;
}
