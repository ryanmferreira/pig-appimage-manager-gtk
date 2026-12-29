#include "fileManager.hpp"

#include "config.hpp"
#include "utils.hpp"

#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <giomm/subprocess.h>
#include <glibmm/error.h>
#include <glibmm/spawn.h>
#include <string>
#include <system_error>
#include <utility>

using namespace Console;

extern Config config;

std::filesystem::path FileManager::getOutputDirectoryPath() {
	std::filesystem::path configStoragePath = config.getOutputDirectoryPath();

	if (std::filesystem::exists(configStoragePath)) {
		return configStoragePath;
	}

	return getHomePath() / defaultOutputSubfolder;
}

std::filesystem::path FileManager::getHomePath() {
	const std::string home = std::getenv("HOME") ? std::getenv("HOME") : "";

	return home;
}

std::filesystem::path FileManager::getConfigFolderPath() {
	std::filesystem::path home = getHomePath();

	if (home.empty()) {
		return {};
	}

	return home / ".config";
}

std::filesystem::path FileManager::getConfigFilePath() {
	return getConfigFolderPath() / "pig" / "config.toml";
}

std::string FileManager::getUser() {
	const std::string user = std::getenv("USER") ? std::getenv("USER") : "";

	return user;
}

void printPermissions(std::filesystem::perms permission) {
	using std::filesystem::perms;

	auto printFlag = [=](char op, perms perm) {
		char result = perms::none == (perm & permission) ? '-' : op;
		Console::print(std::string(1, result));
	};

	Console::print("> (");

	printFlag('r', perms::owner_read);
	printFlag('w', perms::owner_write);
	printFlag('x', perms::owner_exec);
	printFlag('r', perms::group_read);
	printFlag('w', perms::group_write);
	printFlag('x', perms::group_exec);
	printFlag('r', perms::others_read);
	printFlag('w', perms::others_write);
	printFlag('x', perms::others_exec);

	Console::print(")");
	Console::println("");
}

FileResult FileManager::createFolder(const std::filesystem::path& filePath) {
	std::string message;

	try {
		bool created = std::filesystem::create_directories(filePath);

		if (created) {
			message = "Folder " + filePath.string() + " created successfully!";
			Console::printSuccess(message);

			return {true, LogLevel::Success, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		if (error.code() == std::errc::file_exists) {
			message = "Home folder " + filePath.string() + " already exists. Skipping creation.";
			Console::printWarning(message);

			return {false, LogLevel::Warning, std::move(message)};
		} else {
			message = "Error creating folder: " + error.code().message();
			Console::printError(message);

			return {false, LogLevel::Error, std::move(message)};
		}
	}

	return {};
}

FileResult FileManager::copyFile(const std::filesystem::path& sourcePath) {
	std::string message;

	const std::filesystem::path outputDirectoryPath = getOutputDirectoryPath();

	std::filesystem::path appFolderName = sourcePath.stem();
	std::filesystem::path appFolder = outputDirectoryPath / appFolderName;

	std::filesystem::path fileName = sourcePath.filename();

	std::filesystem::path destinationPath = appFolder / fileName;

	try {
		FileResult result = createFolder(appFolder);

		if (result.level == LogLevel::Error) {
			return result;
		}

		if (std::filesystem::exists(destinationPath)) {
			message = "File " + fileName.string() + " already exists in " + outputDirectoryPath.string() + ". Replacing it.";
			Console::printWarning(message);
		}

		bool copied = std::filesystem::copy_file(sourcePath, destinationPath, std::filesystem::copy_options::overwrite_existing);

		if (copied) {
			message = "Copied file " + destinationPath.filename().string();
			Console::printSuccess(message);

			FileResult execResult = giveExecPermissions(destinationPath);

			if (!execResult.ok) {
				return execResult;
			}

			return {true, LogLevel::Success, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error copying file: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::giveExecPermissions(const std::filesystem::path& filePath) {
	std::string message;

	try {
		std::filesystem::permissions(filePath, std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);

		message = "Execution permission added successfully for the file " + filePath.filename().string();
		Console::printSuccess(message);

		printPermissions(std::filesystem::status(filePath).permissions());

		return {true, LogLevel::Success, std::move(message)};
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error giving execution permission: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::launchAppImage(const std::filesystem::path& filePath) {
	Console::printInfo("Attempting to launch " + filePath.filename().string() + "...");
	std::string message;

	try {
		Gio::Subprocess::create({filePath.string()});

		message = "Launching " + filePath.filename().string() + "...";
		Console::printSuccess(message);

		return {true, LogLevel::Success, std::move(message)};
	} catch (const Glib::Error& error) {
		if (error.code() == Glib::SpawnError::ACCES) {
			Console::printInfo("Permission denied. Attempting to grant execute permission...");

			FileResult execResult = giveExecPermissions(filePath);

			if (execResult.ok) {
				return launchAppImage(filePath);
			}
		}

		message = error.what();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}
}

FileResult FileManager::createAppSandboxFolder(const std::filesystem::path& filePath, const std::string& sandboxName) {
	Console::printInfo("Creating ." + sandboxName + " folder for " + filePath.filename().string());
	std::string message;

	try {
		std::filesystem::path sandboxFolder = filePath.string() + "." + sandboxName;

		if (!std::filesystem::exists(sandboxFolder)) {
			FileResult folderResult = createFolder(sandboxFolder);

			if (!folderResult.ok) {
				return {false, LogLevel::Warning, std::move(folderResult.message)};
			}

			message = "Created ." + sandboxName + " folder for " + filePath.filename().string();
			Console::printSuccess(message);
		} else {
			message = "The ." + sandboxName + " folder for " + filePath.filename().string() + " already exists.";
			Console::printWarning(message);
		}

		return {true, LogLevel::Success, std::move(message)};
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error creating ." + sandboxName + " folder: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::removeAppSandboxFolder(const std::filesystem::path& filePath, const std::string& sandboxName) {
	Console::printInfo("Removing ." + sandboxName + " folder for " + filePath.filename().string());
	std::string message;

	try {
		std::filesystem::path sandboxFolder = filePath.string() + "." + sandboxName;

		FileResult result = deleteFileOrFolder(sandboxFolder);

		if (result.ok) {
			message = "Removed ." + sandboxName + " folder for " + filePath.filename().string();
			Console::printSuccess(message);

			return {true, LogLevel::Success, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error removing ." + sandboxName + " folder: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::checkAppSandboxFolderExists(const std::filesystem::path& filePath, const std::string& sandboxName) {
	std::string message;

	try {
		std::filesystem::path sandboxFolder = filePath.string() + "." + sandboxName;

		if (std::filesystem::exists(sandboxFolder)) {
			message = "Found ." + sandboxName + " folder for " + filePath.filename().string();

			return {true, LogLevel::Success, std::move(message)};
		} else {
			message = "The ." + sandboxName + " folder for " + filePath.filename().string() + " does not exist.";

			return {false, LogLevel::Warning, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error searching for ." + sandboxName + " folder: " + error.code().message();

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::deleteFileOrFolder(const std::filesystem::path& filePath) {
	std::string message;

	try {
		if (std::filesystem::exists(filePath)) {
			uintmax_t removedCount = std::filesystem::remove_all(filePath);

			if (removedCount) {
				message = "Deleted file " + filePath.string() + "!";
				Console::printSuccess(message);

				return {true, LogLevel::Success, std::move(message)};
			}
		} else {
			message = "File " + filePath.string() + " does not exist.";
			Console::printWarning(message);

			return {false, LogLevel::Warning, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error deleting file: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::purgeApp(const std::filesystem::path& filePath) {
	std::string message;

	const std::filesystem::path outputDirectoryPath = getOutputDirectoryPath();

	std::filesystem::path appFolder = filePath.parent_path();
	std::filesystem::path storage = appFolder.parent_path();

	if (appFolder == outputDirectoryPath || storage != outputDirectoryPath) {
		message = "File " + filePath.string() + " is not located in the default folder. Cannot uninstall.";
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	if (Utils::toLower(filePath.extension()) != ".appimage") {
		message = "File " + filePath.string() + " is not a valid AppImage.";
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	try {
		if (std::filesystem::exists(filePath)) {
			uintmax_t removedCount = std::filesystem::remove_all(filePath.parent_path());

			if (removedCount) {
				message = "Deleted app " + filePath.filename().string() + "!";
				Console::printSuccess(message);

				return {true, LogLevel::Success, std::move(message)};
			}
		} else {
			message = "File " + filePath.string() + " does not exist.";
			Console::printWarning(message);

			return {false, LogLevel::Warning, std::move(message)};
		}
	} catch (const std::filesystem::filesystem_error& error) {
		message = "Error deleting app: " + error.code().message();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::openAppFolder(const std::filesystem::path& filePath) {
	std::string message;

	try {
		if (std::filesystem::exists(filePath)) {
			Gio::Subprocess::create({"xdg-open", filePath.parent_path().string()});

			message = "Opening folder " + filePath.filename().string() + "...";
			Console::printSuccess(message);

			return {true, LogLevel::Success, std::move(message)};
		} else {
			message = "File " + filePath.string() + " does not exist.";
			Console::printWarning(message);

			return {false, LogLevel::Warning, std::move(message)};
		}
	} catch (const Glib::Error& error) {
		message = error.what();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}

FileResult FileManager::openFolder(const std::filesystem::path& folderPath) {
	std::string message;

	try {
		if (std::filesystem::exists(folderPath) && std::filesystem::is_directory(folderPath)) {
			Gio::Subprocess::create({"xdg-open", folderPath.string()});

			message = "Opening folder " + folderPath.string() + "...";
			Console::printSuccess(message);

			return {true, LogLevel::Success, std::move(message)};
		} else {
			message = "Folder " + folderPath.string() + " does not exist.";
			Console::printWarning(message);

			return {false, LogLevel::Warning, std::move(message)};
		}
	} catch (const Glib::Error& error) {
		message = error.what();
		Console::printError(message);

		return {false, LogLevel::Error, std::move(message)};
	}

	return {};
}