#include "engine/Paths.h"

#include <filesystem>

#if defined(_WIN32)
	#define WIN32_LEAN_AND_MEAN
	#define NOMINMAX
	#include <windows.h>
#elif defined(__APPLE__)
	#include <mach-o/dyld.h>
#else
	#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace
{
	std::string ComputeExecutableDir()
	{
#if defined(_WIN32)
		wchar_t buffer[MAX_PATH];
		const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
		if (length > 0 && length < MAX_PATH)
			return fs::path(std::wstring(buffer, length)).parent_path().string();
#elif defined(__APPLE__)
		char buffer[4096];
		uint32_t size = sizeof(buffer);
		if (_NSGetExecutablePath(buffer, &size) == 0)
			return fs::weakly_canonical(fs::path(buffer)).parent_path().string();
#else
		char buffer[4096];
		const ssize_t length = readlink("/proc/self/exe", buffer, sizeof(buffer) - 1);
		if (length > 0)
		{
			buffer[length] = '\0';
			return fs::path(buffer).parent_path().string();
		}
#endif
		return fs::current_path().string(); // fall back to the working directory
	}
}

namespace Paths
{
	const std::string& ExecutableDir()
	{
		static const std::string dir = ComputeExecutableDir();
		return dir;
	}

	std::string Asset(const std::string& relativePath)
	{
		return (fs::path(ExecutableDir()) / "assets" / relativePath).string();
	}
}
