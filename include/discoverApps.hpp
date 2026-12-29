#pragma once

#include <filesystem>
#include <string>
#include <vector>

enum class AppImageFormat {
	Unknown,
	SquashFS,
	DwarFS
};

struct AppImageMetadata {
	std::string name;
	std::string iconData;
	std::filesystem::path path;
	std::string desktopContents;
	bool hasHomeFolder = false;
	bool hasConfigFolder = false;
	AppImageFormat format = AppImageFormat::Unknown;
};

std::vector<AppImageMetadata> discoverInstalledAppImages(std::filesystem::path storagePath);
void listInstalledAppImages();