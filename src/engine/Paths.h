#pragma once

#include <string>

// Where things live on disk, independent of the working directory the game was started from.
namespace Paths
{
	// Folder that contains the executable, for example .../out/build/x64-Debug
	const std::string& ExecutableDir();

	// Full path of a file inside assets/, for example Asset("shaders/Farm.shader").
	// CMake copies assets/ next to the executable after every build.
	std::string Asset(const std::string& relativePath);
}
