#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct AppImageMetadata {
	std::string appName;
	std::filesystem::path appPath;
	bool hasHomeFolder = false;
	bool hasConfigFolder = false;
};

std::vector<AppImageMetadata> discoverInstalledApps(std::filesystem::path storagePath);
void listInstalledApps();