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
	// Nome do executável do jogo: "wolf.exe" no Windows, "wolf" no Linux.
	const char* gameFileName();
	// Caminho do jogo: primeiro na pasta do editor (baseDir, de SDL_GetBasePath; pode ser vazio), depois na
	// pasta atual. "" se não achar. Não depende da pasta atual quando os dois executáveis estão juntos.
	std::string findGame(const std::string& baseDir);
	// Abre o jogo no mapa em segundo plano, sem passar pelo shell do Windows (o cmd.exe não aceita pasta de rede,
	// como \\wsl.localhost\..., como pasta atual). O jogo herda a pasta atual do editor (data/, maps/).
	// WOLF_EDITOR_DRYRUN no ambiente só imprime "[testar] jogo mapa" (testes). Em falha, error diz o motivo.
	bool launchGame(const std::string& gamePath, const std::string& mapPath, std::string& error);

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
