#include "platform/audio.hpp"

#include <cmath>
#include <cstring>
#include <iostream>

namespace
{
	const float CELL_FALLOFF = 4.0f;	// distância (células) em que o som cai à metade
	const float MAX_DISTANCE = 24.0f;	// além disso, não toca
	const float PAN_WIDTH = 0.8f;		// 1 = som todo num lado; menos deixa um pouco no outro
	const float HALF_PI = 1.57079633f;
}

Audio::Audio()
	: device(0), frequency(0), counter(0), volume(0.8f), listenerX(0.0f), listenerZ(0.0f), listenerYaw(0.0f)
{
	std::memset(this->voices, 0, sizeof(this->voices));
	if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
	{
		std::cerr << "aviso: sem áudio (" << SDL_GetError() << "); o jogo segue mudo" << std::endl;
		return;
	}
	SDL_AudioSpec want;
	SDL_AudioSpec have;
	SDL_zero(want);
	want.freq = 44100;
	want.format = AUDIO_F32SYS;
	want.channels = 2;
	want.samples = 1024;
	want.callback = &Audio::callback;
	want.userdata = this;
	// Pede float estéreo e deixa o SDL converter se o aparelho for diferente (só a frequência pode mudar).
	this->device = SDL_OpenAudioDevice(0, 0, &want, &have, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE);
	if (this->device == 0)
	{
		std::cerr << "aviso: não foi possível abrir o som (" << SDL_GetError() << "); o jogo segue mudo" << std::endl;
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
		return;
	}
	this->frequency = have.freq;
	std::cout << "Áudio: " << SDL_GetCurrentAudioDriver() << ", " << have.freq << " Hz" << std::endl;
	SDL_PauseAudioDevice(this->device, 0);
}

Audio::~Audio()
{
	if (this->device != 0)
	{
		SDL_CloseAudioDevice(this->device);
		SDL_QuitSubSystem(SDL_INIT_AUDIO);
	}
}

bool Audio::enabled() const
{
	return this->device != 0;
}

bool Audio::loadWav(const std::string& path, Sound& out)
{
	SDL_AudioSpec spec;
	Uint8* buffer = 0;
	Uint32 length = 0;
	if (!SDL_LoadWAV(path.c_str(), &spec, &buffer, &length))
	{
		std::cerr << path << ": aviso: som não carregado (" << SDL_GetError() << ")" << std::endl;
		return false;
	}
	// Converte para float mono na frequência do aparelho; o mixer espalha para os dois lados.
	SDL_AudioCVT cvt;
	if (SDL_BuildAudioCVT(&cvt, spec.format, spec.channels, spec.freq, AUDIO_F32SYS, 1, this->frequency) < 0)
	{
		std::cerr << path << ": aviso: formato de som não suportado (" << SDL_GetError() << ")" << std::endl;
		SDL_FreeWAV(buffer);
		return false;
	}
	std::vector<Uint8> data(static_cast<std::size_t>(length) * static_cast<std::size_t>(cvt.len_mult > 0 ? cvt.len_mult : 1));
	if (length > 0)
		std::memcpy(&data[0], buffer, length);
	SDL_FreeWAV(buffer);
	cvt.len = static_cast<int>(length);
	if (cvt.needed)
	{
		cvt.buf = data.empty() ? 0 : &data[0];
		if (SDL_ConvertAudio(&cvt) != 0)
		{
			std::cerr << path << ": aviso: não foi possível converter o som (" << SDL_GetError() << ")" << std::endl;
			return false;
		}
	}
	std::size_t bytes = cvt.needed ? static_cast<std::size_t>(cvt.len_cvt) : static_cast<std::size_t>(length);
	out.samples.resize(bytes / sizeof(float));
	if (!out.samples.empty())
		std::memcpy(&out.samples[0], &data[0], out.samples.size() * sizeof(float));
	return !out.samples.empty();
}

void Audio::loadCatalog(const std::map<std::string, std::string>& catalog)
{
	if (this->device == 0)
		return;
	SDL_LockAudioDevice(this->device);
	std::memset(this->voices, 0, sizeof(this->voices));
	SDL_UnlockAudioDevice(this->device);
	this->sounds.clear();
	this->files.clear();
	for (std::map<std::string, std::string>::const_iterator it = catalog.begin(); it != catalog.end(); ++it)
	{
		std::map<std::string, Sound>::iterator file = this->files.find(it->second);
		if (file == this->files.end())
		{
			Sound sound;
			if (!this->loadWav(it->second, sound))
				continue;
			file = this->files.insert(std::make_pair(it->second, sound)).first;
		}
		this->sounds[it->first] = &file->second;
	}
}

void Audio::setVolume(int percent)
{
	if (percent < 0)
		percent = 0;
	if (percent > 100)
		percent = 100;
	if (this->device == 0)
	{
		this->volume = static_cast<float>(percent) / 100.0f;
		return;
	}
	SDL_LockAudioDevice(this->device);
	this->volume = static_cast<float>(percent) / 100.0f;
	SDL_UnlockAudioDevice(this->device);
}

void Audio::setListener(float x, float z, float yawDegrees)
{
	this->listenerX = x;
	this->listenerZ = z;
	this->listenerYaw = yawDegrees;
}

void Audio::play(const std::string& event, const std::string& name, bool positional, float x, float z)
{
	if (this->device == 0)
		return;
	std::map<std::string, const Sound*>::const_iterator it = this->sounds.end();
	if (!name.empty())
		it = this->sounds.find(event + " " + name);
	if (it == this->sounds.end())
		it = this->sounds.find(event);
	if (it == this->sounds.end())
		return;

	float left = 1.0f;
	float right = 1.0f;
	if (positional)
	{
		float dx = x - this->listenerX;
		float dz = z - this->listenerZ;
		float distance = std::sqrt(dx * dx + dz * dz);
		if (distance > MAX_DISTANCE)
			return;
		float gain = 1.0f / (1.0f + distance / CELL_FALLOFF);
		// Lado: produto escalar com o vetor "direita" da câmera (o mesmo do CameraSystem: forward x up).
		float yaw = this->listenerYaw * 3.14159265f / 180.0f;
		float pan = 0.0f;
		if (distance > 0.001f)
			pan = (dx * -std::sin(yaw) + dz * std::cos(yaw)) / distance * PAN_WIDTH;
		// Pan de potência constante: no meio cada lado fica com ~0,71.
		float angle = (pan + 1.0f) * 0.5f * HALF_PI;
		left = gain * std::cos(angle) * 1.41421356f;
		right = gain * std::sin(angle) * 1.41421356f;
	}

	SDL_LockAudioDevice(this->device);
	int slot = 0;
	for (int i = 0; i < MAX_VOICES; ++i)
	{
		if (!this->voices[i].sound)
		{
			slot = i;
			break;
		}
		if (this->voices[i].started < this->voices[slot].started)
			slot = i;
	}
	Voice voice = {it->second, 0, left, right, ++this->counter};
	this->voices[slot] = voice;
	SDL_UnlockAudioDevice(this->device);
}

void Audio::callback(void* userdata, Uint8* stream, int length)
{
	static_cast<Audio*>(userdata)->mix(reinterpret_cast<float*>(stream), length / static_cast<int>(2 * sizeof(float)));
}

void Audio::mix(float* out, int frames)
{
	std::memset(out, 0, static_cast<std::size_t>(frames) * 2 * sizeof(float));
	for (int v = 0; v < MAX_VOICES; ++v)
	{
		Voice& voice = this->voices[v];
		if (!voice.sound)
			continue;
		const std::vector<float>& samples = voice.sound->samples;
		float left = voice.left * this->volume;
		float right = voice.right * this->volume;
		int n = 0;
		while (n < frames && voice.position < samples.size())
		{
			float s = samples[voice.position++];
			out[2 * n] += s * left;
			out[2 * n + 1] += s * right;
			++n;
		}
		if (voice.position >= samples.size())
			voice.sound = 0;
	}
	// Limita a soma para não estourar quando muitos sons tocam juntos.
	for (int i = 0; i < frames * 2; ++i)
	{
		if (out[i] > 1.0f)
			out[i] = 1.0f;
		else if (out[i] < -1.0f)
			out[i] = -1.0f;
	}
}
