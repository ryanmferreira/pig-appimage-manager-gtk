#include "discoverApps.hpp"

#include "fileManagement.hpp"
#include "utils.hpp"

#include <algorithm>
#include <filesystem>
#include <utility>

using namespace Console;

extern FileManagement fileManager;

std::vector<AppImageMetadata> discoverInstalledApps(std::filesystem::path storagePath) {
	std::vector<AppImageMetadata> installedApps;

	Console::printInfo("Scanning " + storagePath.string() + " folder...");

	if (!std::filesystem::exists(storagePath)) {
		printError("No default folder detected. Aborting program");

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
				app.appName = appName;
				app.appPath = appBinaryPath;
				app.hasConfigFolder = fileManager.checkAppSandboxFolderExists(appBinaryPath, "config").ok;
				app.hasHomeFolder = fileManager.checkAppSandboxFolderExists(appBinaryPath, "home").ok;

				installedApps.push_back(app);
			}
		}
	}

	auto sortedApps = std::move(installedApps);

	std::sort(sortedApps.begin(), sortedApps.end(), [](const AppImageMetadata& a, const AppImageMetadata& b) {
		return Utils::toLower(a.appName) < Utils::toLower(b.appName);
	});

	return sortedApps;
}

void listInstalledApps() {
	std::vector<AppImageMetadata> installedApps = discoverInstalledApps(fileManager.getOutputDirectoryPath());

	Console::println("\n> Installed AppImage apps:");

	if (installedApps.empty()) {
		Console::printInfo("No AppImage apps found in the default folder.");
		return;
	}

	for (const AppImageMetadata& app : installedApps) {
		Console::println(" - " + app.appName + " (" + app.appPath.string() + ")");
	}
}