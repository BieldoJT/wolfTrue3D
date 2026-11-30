#ifndef MAP_MAP_FILES_HPP
# define MAP_MAP_FILES_HPP

# include <string>
# include <vector>

// Arquivos de mapa: listar uma pasta e separar pasta/arquivo. Só biblioteca padrão + dirent (Linux e MinGW).
// Usado pelo menu de mapas do jogo e pelo editor.
namespace MapFiles
{
	// Arquivos ".txt" da pasta (sem os que começam com '.'), em ordem alfabética.
	std::vector<std::string> listMaps(const std::string& folder);
	bool exists(const std::string& path);
	std::string folderOf(const std::string& path);	// "maps/x.txt" -> "maps/"
	std::string fileOf(const std::string& path);	// "maps/x.txt" -> "x.txt"
}

#endif
