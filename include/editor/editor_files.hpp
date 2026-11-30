#ifndef EDITOR_FILES_HPP
# define EDITOR_FILES_HPP

# include <string>
# include <vector>

// Arquivos do editor: nome de "Salvar como" e abrir o jogo (listar mapas fica em map/map_files). Só biblioteca padrão.
namespace EditorFiles
{
	// Nome aceito em "Salvar como": letras, números, '-' e '_' (sem pasta nem extensão).
	bool validName(const std::string& name);
	// Comando que abre o jogo no mapa, em segundo plano ("./wolf" no Linux, "wolf.exe" no Windows).
	std::string gameCommand(const std::string& mapPath);
	// Roda o comando (std::system). WOLF_EDITOR_DRYRUN no ambiente só imprime (testes).
	bool launch(const std::string& command);
}

#endif
