#include "map/map_files.hpp"

#include <dirent.h>

#include <algorithm>
#include <fstream>

namespace MapFiles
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
}
