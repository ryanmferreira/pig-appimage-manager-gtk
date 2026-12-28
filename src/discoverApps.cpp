#include "discoverApps.hpp"

#include "fileManagement.hpp"
#include "utils.hpp"

#include <algorithm>
#include <appimage/appimage.h>
#include <cstdlib>
#include <filesystem>
#include <utility>

extern FileManagement fileManager;

static std::string searchIcon(const std::filesystem::path& app) {
	char* buffer = nullptr;
	unsigned long size = 0;

	bool result = appimage_read_file_into_buffer_following_symlinks(app.c_str(), ".DirIcon", &buffer, &size);

	if (!result) {
		std::free(buffer);
		return "";
	}

	std::string icon(buffer, size);
	std::free(buffer);

	return icon;
}

std::vector<AppImageMetadata> discoverInstalledAppImages(std::filesystem::path storagePath) {
	std::vector<AppImageMetadata> installedAppImages;

	Console::printInfo("Scanning " + storagePath.string() + " folder...");

	if (!std::filesystem::exists(storagePath)) {
		Console::printError("No default folder detected. Aborting program");

		return installedAppImages;
	}

	for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(storagePath)) {
		if (entry.is_directory()) {
			std::filesystem::path subFolder = entry.path();
			std::string appName = subFolder.filename().string();

			std::filesystem::path appImagePath;

			for (const std::filesystem::directory_entry& file : std::filesystem::directory_iterator(subFolder)) {
				std::filesystem::path extension = file.path().extension();

				if (Utils::toLower(extension.string()) == ".appimage") {
					appImagePath = file.path();
					break;
				}
			}

			if (!appImagePath.empty()) {
				AppImageMetadata appImage;

				appImage.name = std::move(appName);

				appImage.hasConfigFolder = fileManager.checkAppSandboxFolderExists(appImagePath, "config").ok;
				appImage.hasHomeFolder = fileManager.checkAppSandboxFolderExists(appImagePath, "home").ok;

				appImage.path = std::move(appImagePath);

				appImage.icon = searchIcon(appImage.path);

				installedAppImages.push_back(std::move(appImage));
			}
		}
	}

	std::sort(installedAppImages.begin(), installedAppImages.end(), [](const AppImageMetadata& a, const AppImageMetadata& b) {
		return Utils::toLower(a.name) < Utils::toLower(b.name);
	});

	return installedAppImages;
}

void listInstalledAppImages() {
	std::vector<AppImageMetadata> installedApps = discoverInstalledAppImages(fileManager.getOutputDirectoryPath());

	Console::println("\n> Installed AppImage apps:");

	if (installedApps.empty()) {
		Console::printInfo("No AppImage apps found in the default folder.");
		return;
	}

	for (const AppImageMetadata& app : installedApps) {
		Console::println(" - " + app.name + " (" + app.path.string() + ")");
	}
}