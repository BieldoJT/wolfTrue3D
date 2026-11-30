// wolf-editor: editor de mapas do wolfTrue3D (ver docs/04-editor.md).
//   ./wolf-editor             mapa novo
//   ./wolf-editor maps/x.txt  abre (ou cria, se não existir) o mapa
#include "editor/editor_app.hpp"

#include <exception>
#include <iostream>
#include <string>

// Assinatura completa: no Windows o SDL renomeia main para SDL_main.
int main(int argc, char** argv)
{
	try
	{
		EditorApp app(argc > 1 ? argv[1] : "");
		app.run();
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return 1;
	}
	return 0;
}
