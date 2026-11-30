#ifndef EDITOR_FILES_HPP
# define EDITOR_FILES_HPP

# include <string>
# include <vector>

// Arquivos do editor: listar mapas e abrir o jogo. Só biblioteca padrão + dirent (Linux e MinGW).
namespace EditorFiles
{
	// Arquivos ".txt" da pasta (sem os que começam com '.'), em ordem alfabética.
	std::vector<std::string> listMaps(const std::string& folder);
	bool exists(const std::string& path);
	// Nome aceito em "Salvar como": letras, números, '-' e '_' (sem pasta nem extensão).
	bool validName(const std::string& name);
	std::string folderOf(const std::string& path);	// "maps/x.txt" -> "maps/"
	std::string fileOf(const std::string& path);	// "maps/x.txt" -> "x.txt"
	// Comando que abre o jogo no mapa, em segundo plano ("./wolf" no Linux, "wolf.exe" no Windows).
	std::string gameCommand(const std::string& mapPath);
	// Roda o comando (std::system). WOLF_EDITOR_DRYRUN no ambiente só imprime (testes).
	bool launch(const std::string& command);
}

#endif
