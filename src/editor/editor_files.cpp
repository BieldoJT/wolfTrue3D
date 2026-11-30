#include "editor/editor_files.hpp"

#include <dirent.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace EditorFiles
{
	std::vector<std::string> listMaps(const std::string& folder)
	{
		std::vector<std::string> out;
		DIR* dir = opendir(folder.c_str());
		if (!dir)
			return out;
		while (dirent* entry = readdir(dir))
		{
			std::string name = entry->d_name;
			if (name.empty() || name[0] == '.' || name.size() < 5 || name.substr(name.size() - 4) != ".txt")
				continue;
			out.push_back(name);
		}
		closedir(dir);
		std::sort(out.begin(), out.end());
		return out;
	}

	bool exists(const std::string& path)
	{
		std::ifstream file(path.c_str());
		return static_cast<bool>(file);
	}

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

	std::string folderOf(const std::string& path)
	{
		std::size_t slash = path.find_last_of("/\\");
		return slash == std::string::npos ? std::string() : path.substr(0, slash + 1);
	}

	std::string fileOf(const std::string& path)
	{
		std::size_t slash = path.find_last_of("/\\");
		return slash == std::string::npos ? path : path.substr(slash + 1);
	}

	std::string gameCommand(const std::string& mapPath)
	{
#ifdef _WIN32
		return "start \"\" wolf.exe \"" + mapPath + "\"";
#else
		return "./wolf '" + mapPath + "' &";
#endif
	}

	bool launch(const std::string& command)
	{
		if (std::getenv("WOLF_EDITOR_DRYRUN"))
		{
			std::cout << "[testar] " << command << std::endl;
			return true;
		}
		return std::system(command.c_str()) == 0;
	}
}
