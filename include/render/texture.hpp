#ifndef RENDER_TEXTURE_HPP
# define RENDER_TEXTURE_HPP

# include <map>
# include <memory>
# include <set>
# include <string>

class Texture
{
	private:
		unsigned int id;
		int pixelWidth;
		int pixelHeight;

	public:
		Texture();
		~Texture();

		bool loadFromFile(const std::string& path);
		void bind() const;
		int width() const;		// em pixels (0 antes de carregar)
		int height() const;
};

class TextureCatalog
{
	private:
		std::map<int, std::unique_ptr<Texture> > textures;

	public:
		bool load(const std::string& catalogPath);
		// Carrega uma textura nova sem reler o catálogo (o editor usa ao importar). false se a imagem não abre.
		bool add(int textureId, const std::string& path);
		Texture* find(int textureId) const;
		std::set<int> ids() const;
};

#endif
