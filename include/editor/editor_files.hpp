#ifndef EDITOR_FILES_HPP
# define EDITOR_FILES_HPP

# include <set>
# include <string>
# include <vector>

// Arquivos do editor: nome de "Salvar como", abrir o jogo e importar texturas (listar mapas fica em
// map/map_files). Só biblioteca padrão + dirent; testado por tests/editor_test.cpp.
namespace EditorFiles
{
	// Nome aceito em "Salvar como": letras, números, '-' e '_' (sem pasta nem extensão).
	bool validName(const std::string& name);
	// Comando que abre o jogo no mapa, em segundo plano ("./wolf" no Linux, "wolf.exe" no Windows).
	std::string gameCommand(const std::string& mapPath);
	// Roda o comando (std::system). WOLF_EDITOR_DRYRUN no ambiente só imprime (testes).
	bool launch(const std::string& command);

	// --- Importar texturas ---
	// Extensão que o stb_image abre: .png, .jpg, .jpeg, .bmp, .tga (maiúsculas ou minúsculas).
	bool isImageName(const std::string& name);
	// Imagens da pasta (sem as que começam com '.'), em ordem alfabética.
	std::vector<std::string> listImages(const std::string& folder);
	// Id para uma textura nova: o maior id + 1 (1 se o catálogo está vazio). Ids nunca são reaproveitados.
	int nextTextureId(const std::set<int>& ids);
	// Acrescenta "id caminho" no fim do catálogo (data/textures.txt), sem reescrever o resto (comentários ficam).
	bool appendTextureEntry(const std::string& catalogPath, int id, const std::string& imagePath);
	// Nome de arquivo limpo para assets: minúsculas, sem acento, espaço vira '_', só letras, números, '-', '_' e '.'.
	std::string cleanFileName(const std::string& name);
	// Copia a imagem para a pasta com o nome limpo. Se já existe um arquivo igual (mesmo conteúdo) com esse nome,
	// usa ele sem copiar; se existe um diferente, acrescenta -2, -3... Devolve "pasta/nome" ou "" se falhou.
	std::string importCopy(const std::string& source, const std::string& folder);
}

#endif
