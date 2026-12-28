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
	std::string icon;
	std::filesystem::path path;
	std::string desktop;
	bool hasHomeFolder = false;
	bool hasConfigFolder = false;
	AppImageFormat format = AppImageFormat::Unknown;
};

std::vector<AppImageMetadata> discoverInstalledAppImages(std::filesystem::path storagePath);
void listInstalledAppImages();