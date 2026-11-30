#include "editor/editor_files.hpp"

#include <cstdlib>
#include <iostream>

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
