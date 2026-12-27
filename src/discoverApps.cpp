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
	char* buf = nullptr;
	unsigned long size = 0;

	bool result = appimage_read_file_into_buffer_following_symlinks(app.c_str(), ".DirIcon", &buf, &size);

	if (!result) {
		return "";
	}

	std::string icon(buf, size);
	std::free(buf);

	return icon;
}

std::vector<AppImageMetadata> discoverInstalledApps(std::filesystem::path storagePath) {
	std::vector<AppImageMetadata> installedApps;

	Console::printInfo("Scanning " + storagePath.string() + " folder...");

	if (!std::filesystem::exists(storagePath)) {
		Console::printError("No default folder detected. Aborting program");

		return installedApps;
	}

	for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(storagePath)) {
		if (entry.is_directory()) {
			std::filesystem::path subFolder = entry.path();
			std::string appName = subFolder.filename().string();

			std::filesystem::path appBinaryPath;

			for (const std::filesystem::directory_entry& file : std::filesystem::directory_iterator(subFolder)) {
				std::filesystem::path extension = file.path().extension();

				if (Utils::toLower(extension.string()) == ".appimage") {
					appBinaryPath = file.path();
					break;
				}
			}

			if (!appBinaryPath.empty()) {
				AppImageMetadata app;

				app.name = std::move(appName);
				app.hasConfigFolder = fileManager.checkAppSandboxFolderExists(appBinaryPath, "config").ok;
				app.hasHomeFolder = fileManager.checkAppSandboxFolderExists(appBinaryPath, "home").ok;
				app.path = std::move(appBinaryPath);

				app.icon = searchIcon(app.path);

				installedApps.push_back(std::move(app));
			}
		}
	}

	std::sort(installedApps.begin(), installedApps.end(), [](const AppImageMetadata& a, const AppImageMetadata& b) {
		return Utils::toLower(a.name) < Utils::toLower(b.name);
	});

	return installedApps;
}

void listInstalledApps() {
	std::vector<AppImageMetadata> installedApps = discoverInstalledApps(fileManager.getOutputDirectoryPath());

	Console::println("\n> Installed AppImage apps:");

	if (installedApps.empty()) {
		Console::printInfo("No AppImage apps found in the default folder.");
		return;
	}

	for (const AppImageMetadata& app : installedApps) {
		Console::println(" - " + app.name + " (" + app.path.string() + ")");
	}
}