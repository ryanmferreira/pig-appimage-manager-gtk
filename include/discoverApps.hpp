#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct AppImageMetadata {
	std::string appName;
	fs::path appPath;
	bool hasHomeFolder = false;
	bool hasConfigFolder = false;
};

std::vector<AppImageMetadata> discoverInstalledApps(fs::path storagePath);
void listInstalledApps();