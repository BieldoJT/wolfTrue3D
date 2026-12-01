#ifndef PLATFORM_AUDIO_HPP
# define PLATFORM_AUDIO_HPP

# include <SDL.h>

# include <map>
# include <string>
# include <vector>

// Áudio com o SDL2 puro (sem SDL_mixer): abre o aparelho em float estéreo, carrega WAVs com SDL_LoadWAV
// (convertidos para o formato do aparelho) e mistura até MAX_VOICES sons no callback.
// Sons posicionais caem com a distância e vão para o lado esquerdo/direito conforme a câmera.
// Sem aparelho de som (ou com o driver recusado) o jogo segue mudo, com um aviso no stderr.
class Audio
{
	public:
		static const int MAX_VOICES = 16;

		Audio();
		~Audio();

		bool enabled() const;
		// Catálogo de data/sounds.txt (chave "evento" ou "evento nome" -> arquivo). Arquivo ruim: aviso e mudo.
		void loadCatalog(const std::map<std::string, std::string>& files);
		void setVolume(int percent);	// 0-100
		// Ouvinte: posição no chão e yaw da câmera em graus (mesma convenção da Camera).
		void setListener(float x, float z, float yawDegrees);
		// Toca "evento nome" se o catálogo tiver, senão "evento". Sem som no catálogo: nada.
		void play(const std::string& event, const std::string& name, bool positional, float x, float z);

	private:
		struct Sound
		{
			std::vector<float> samples;	// mono, na frequência do aparelho
		};

		struct Voice
		{
			const Sound* sound;
			std::size_t position;
			float left;
			float right;
			unsigned int started;	// ordem de início (a mais antiga cede lugar)
		};

		SDL_AudioDeviceID device;
		int frequency;
		std::map<std::string, Sound> files;			// arquivo -> amostras (um arquivo pode servir várias chaves)
		std::map<std::string, const Sound*> sounds;	// chave do catálogo -> som
		Voice voices[MAX_VOICES];
		unsigned int counter;
		float volume;
		float listenerX;
		float listenerZ;
		float listenerYaw;

		Audio(const Audio&);
		Audio& operator=(const Audio&);

		bool loadWav(const std::string& path, Sound& out);
		static void callback(void* userdata, Uint8* stream, int length);
		void mix(float* out, int frames);
};

#endif
