#include "discoverApps.hpp"

#include "fileManagement.hpp"
#include "utils.hpp"

#include <algorithm>
#include <appimage/appimage.h>
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <sstream>
#include <string>
#include <utility>

extern FileManagement fileManager;

AppImageFormat detectAppImageFormat(const std::filesystem::path& path) {
	std::ifstream file(path, std::ios::binary);

	if (!file) {
		return AppImageFormat::Unknown;
	}

	std::array<char, 6> magicBytes{};

	file.seekg(appimage_get_payload_offset(path.c_str()));

	file.read(magicBytes.data(), magicBytes.size());

	if (magicBytes[0] == 'h' && magicBytes[1] == 's' && magicBytes[2] == 'q' && magicBytes[3] == 's') {
		return AppImageFormat::SquashFS;
	}

	if (magicBytes[0] == 'D' && magicBytes[1] == 'W' && magicBytes[2] == 'A' && magicBytes[3] == 'R' && magicBytes[4] == 'F' && magicBytes[5] == 'S') {
		return AppImageFormat::DwarFS;
	}

	return AppImageFormat::Unknown;
}

static std::string searchIcon(const std::filesystem::path& app, const std::string& iconName) {
	char* buffer = nullptr;
	unsigned long size = 0;

	if (!appimage_read_file_into_buffer_following_symlinks(app.c_str(), iconName.c_str(), &buffer, &size)) {
		return "";
	}

	std::string icon(buffer, size);
	std::free(buffer);

	return icon;
}

static std::string getDesktopFile(const std::filesystem::path& app) {
	char** files = appimage_list_files(app.c_str());

	if (!files) {
		return "";
	}

	std::string desktopPath;

	for (char** file = files; *file != nullptr; ++file) {
		std::string_view path(*file);

		if (path.ends_with(".desktop")) {
			desktopPath = path;
			break;
		}
	}

	appimage_string_list_free(files);

	if (desktopPath.empty()) {
		return "";
	}

	char* buffer = nullptr;
	unsigned long size = 0;

	if (!appimage_read_file_into_buffer_following_symlinks(app.c_str(), desktopPath.c_str(), &buffer, &size)) {
		return "";
	}

	std::string desktopFile(buffer, size);
	std::free(buffer);

	return desktopFile;
}

static std::string getDesktopField(const std::string& desktop, const std::string& field) {
	std::istringstream stream(desktop);
	std::string line;

	while (std::getline(stream, line)) {
		if (line.starts_with(field + "=")) {
			return line.substr(field.size() + 1);
		}
	}

	return "";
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

				appImage.hasConfigFolder = fileManager.checkAppSandboxFolderExists(appImagePath, "config").ok;
				appImage.hasHomeFolder = fileManager.checkAppSandboxFolderExists(appImagePath, "home").ok;

				appImage.path = std::move(appImagePath);

				std::string desktop = getDesktopFile(appImage.path);

				appImage.name = getDesktopField(desktop, "Name");

				if (appImage.name.empty()) {
					appImage.name = appName;
				}

				appImage.format = detectAppImageFormat(appImage.path);

				const std::vector<std::string> supportedIcons = {".svg", ".png", ".jpg", ".ico"};

				for (const std::string& iconExtension : supportedIcons) {
					appImage.icon = searchIcon(appImage.path, (getDesktopField(desktop, "Icon") + iconExtension).c_str());

					if (!appImage.icon.empty()) {
						break;
					}
				}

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