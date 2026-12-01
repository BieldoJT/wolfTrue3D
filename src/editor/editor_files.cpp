#include "editor/editor_files.hpp"

#include "map/map_files.hpp"

#include <dirent.h>
#ifdef _WIN32
# include <windows.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <iterator>

namespace
{
	std::string lower(std::string text)
	{
		for (std::size_t i = 0; i < text.size(); ++i)
			if (text[i] >= 'A' && text[i] <= 'Z')
				text[i] = static_cast<char>(text[i] - 'A' + 'a');
		return text;
	}

	bool readAll(const std::string& path, std::string& out)
	{
		std::ifstream file(path.c_str(), std::ios::binary);
		if (!file)
			return false;
		out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
		return true;
	}
}

namespace EditorFiles
{
	bool validName(const std::string& name)
	{
		if (name.empty() || name.size() > 40)
			return false;
		for (std::size_t i = 0; i < name.size(); ++i)
		{
			char c = name[i];
			bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_';
			if (!ok)
				return false;
		}
		return true;
	}

	const char* gameFileName()
	{
#ifdef _WIN32
		return "wolf.exe";
#else
		return "wolf";
#endif
	}

	std::string findGame(const std::string& baseDir)
	{
		if (!baseDir.empty())
		{
			std::string dir = baseDir;
			char last = dir[dir.size() - 1];
			if (last != '/' && last != '\\')
				dir += "/";
			std::string beside = dir + gameFileName();
			if (MapFiles::exists(beside))
				return beside;
		}
		std::string here = std::string("./") + gameFileName();
		if (MapFiles::exists(here))
			return here;
		return "";
	}

#ifdef _WIN32
	namespace
	{
		std::wstring wide(const std::string& text)
		{
			if (text.empty())
				return std::wstring();
			int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, 0, 0);
			if (size <= 0)
				return std::wstring();
			std::wstring out(static_cast<std::size_t>(size), L'\0');
			MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, &out[0], size);
			out.resize(static_cast<std::size_t>(size - 1));
			return out;
		}
	}
#endif

	bool launchGame(const std::string& gamePath, const std::string& mapPath, std::string& error)
	{
		error.clear();
		if (gamePath.find('"') != std::string::npos || mapPath.find('"') != std::string::npos
			|| gamePath.find('\'') != std::string::npos || mapPath.find('\'') != std::string::npos)
		{
			error = "CAMINHO COM ASPAS";
			return false;
		}
		if (std::getenv("WOLF_EDITOR_DRYRUN"))
		{
			std::cout << "[testar] " << gamePath << " " << mapPath << std::endl;
			return true;
		}
#ifdef _WIN32
		// CreateProcess direto (sem cmd.exe): aceita a pasta atual em rede e não abre console extra.
		std::wstring line = wide("\"" + gamePath + "\" \"" + mapPath + "\"");
		std::vector<wchar_t> buffer(line.begin(), line.end());
		buffer.push_back(L'\0');
		STARTUPINFOW startup;
		ZeroMemory(&startup, sizeof(startup));
		startup.cb = sizeof(startup);
		PROCESS_INFORMATION process;
		ZeroMemory(&process, sizeof(process));
		if (!CreateProcessW(0, &buffer[0], 0, 0, FALSE, 0, 0, 0, &startup, &process))
		{
			std::ostringstream code;
			code << "ERRO " << GetLastError() << " DO WINDOWS";
			error = code.str();
			return false;
		}
		CloseHandle(process.hThread);
		CloseHandle(process.hProcess);
		return true;
#else
		if (std::system(("'" + gamePath + "' '" + mapPath + "' &").c_str()) != 0)
		{
			error = "O SHELL RECUSOU O COMANDO";
			return false;
		}
		return true;
#endif
	}

	bool isImageName(const std::string& name)
	{
		std::size_t dot = name.find_last_of('.');
		if (dot == std::string::npos || dot == 0)
			return false;
		std::string ext = lower(name.substr(dot + 1));
		return ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "bmp" || ext == "tga";
	}

	std::vector<std::string> listImages(const std::string& folder)
	{
		std::vector<std::string> out;
		DIR* dir = opendir(folder.c_str());
		if (!dir)
			return out;
		while (dirent* entry = readdir(dir))
		{
			std::string name = entry->d_name;
			if (!name.empty() && name[0] != '.' && isImageName(name))
				out.push_back(name);
		}
		closedir(dir);
		std::sort(out.begin(), out.end());
		return out;
	}

	int nextTextureId(const std::set<int>& ids)
	{
		return ids.empty() ? 1 : *ids.rbegin() + 1;
	}

	bool appendTextureEntry(const std::string& catalogPath, int id, const std::string& imagePath)
	{
		std::string current;
		readAll(catalogPath, current);	// catálogo ausente: cria
		std::ofstream file(catalogPath.c_str(), std::ios::binary | std::ios::app);
		if (!file)
			return false;
		if (!current.empty() && current[current.size() - 1] != '\n')
			file << "\n";
		file << id << " " << imagePath << "\n";
		return static_cast<bool>(file);
	}

	std::string cleanFileName(const std::string& name)
	{
		std::string out;
		for (std::size_t i = 0; i < name.size(); ++i)
		{
			unsigned char c = static_cast<unsigned char>(name[i]);
			if (c == 0xC3 && i + 1 < name.size())
			{
				// Acentos do português (UTF-8 C3 xx): vira a letra sem acento.
				unsigned char d = static_cast<unsigned char>(name[i + 1]) & 0x1F;
				++i;
				if (d <= 0x05) out += 'a';
				else if (d == 0x07) out += 'c';
				else if (d >= 0x08 && d <= 0x0B) out += 'e';
				else if (d >= 0x0C && d <= 0x0F) out += 'i';
				else if (d == 0x11) out += 'n';
				else if (d >= 0x12 && d <= 0x16) out += 'o';
				else if (d >= 0x19 && d <= 0x1C) out += 'u';
				else out += '_';
				continue;
			}
			if (c >= 0x80)
			{
				while (i + 1 < name.size() && (static_cast<unsigned char>(name[i + 1]) & 0xC0) == 0x80)
					++i;
				out += '_';
				continue;
			}
			char ch = static_cast<char>(c);
			if (ch >= 'A' && ch <= 'Z')
				ch = static_cast<char>(ch - 'A' + 'a');
			bool ok = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.';
			out += ok ? ch : '_';
		}
		if (out.empty() || out[0] == '.')
			out = "imagem" + out;
		return out;
	}

	std::string importCopy(const std::string& source, const std::string& folder)
	{
		std::string data;
		if (!readAll(source, data) || data.empty())
			return "";
		std::string prefix = folder;
		if (!prefix.empty() && prefix[prefix.size() - 1] != '/')
			prefix += "/";
		std::string clean = cleanFileName(MapFiles::fileOf(source));
		std::size_t dot = clean.find_last_of('.');
		std::string stem = dot == std::string::npos ? clean : clean.substr(0, dot);
		std::string ext = dot == std::string::npos ? "" : lower(clean.substr(dot));
		for (int n = 1; n < 1000; ++n)
		{
			std::ostringstream name;
			name << prefix << stem;
			if (n > 1)
				name << "-" << n;
			name << ext;
			std::string target = name.str();
			std::string existing;
			if (readAll(target, existing))
			{
				if (existing == data)
					return target;	// a mesma imagem já está na pasta
				continue;
			}
			std::ofstream out(target.c_str(), std::ios::binary);
			out << data;
			return out ? target : std::string();
		}
		return "";
	}
}
