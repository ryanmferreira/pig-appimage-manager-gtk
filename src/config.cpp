#include "config.hpp"

#include "fileManager.hpp"
#include "utils.hpp"

#include <filesystem>
#include <fstream>
#include <optional>
#include <utility>

extern FileManager fileManager;

std::optional<toml::table> Config::getConfig() {
	const std::filesystem::path configPath = fileManager.getConfigFilePath();

	if (!std::filesystem::exists(configPath)) {
		return std::nullopt;
	}

	try {
		return toml::parse_file(configPath.string());
	} catch (const toml::parse_error& err) {
		Console::printError("Invalid config file " + configPath.string() + ": " + std::string(err.description()));

		return std::nullopt;
	}
}

FileResult Config::createConfigFile() {
	const std::filesystem::path configPath = fileManager.getConfigFilePath();

	auto folderResult = fileManager.createFolder(configPath.parent_path());

	if (folderResult.level == LogLevel::Error) {
		return {false, LogLevel::Error, "Could not create config directory: " + configPath.parent_path().string() + " - " + folderResult.message};
	}

	toml::table configTable;

	if (std::filesystem::exists(configPath) && std::filesystem::is_regular_file(configPath)) {
		auto existingConfig = getConfig();

		if (!existingConfig) {
			return {false, LogLevel::Error, "Config file is invalid, not overwriting: " + configPath.string()};
		}

		configTable = std::move(*existingConfig);
	}

	if (configTable.contains("outputDirectoryPath")) {
		return {true, LogLevel::Success, "Config file already up to date."};
	}

	configTable.insert_or_assign("outputDirectoryPath", fileManager.getOutputDirectoryPath().string());

	std::ofstream file(configPath);

	if (!file.is_open()) {
		return {false, LogLevel::Error, "Could not open config file for writing: " + configPath.string()};
	}

	file << configTable << '\n';
	file.close();

	if (file.fail()) {
		return {false, LogLevel::Error, "Failed to write config file: " + configPath.string()};
	}

	Console::printSuccess("Config file created successfully at: " + configPath.string());
	return {true, LogLevel::Success, "Config file created successfully."};
}

void Config::setOutputDirectoryPath(std::string newPath) {
	const std::filesystem::path configPath = fileManager.getConfigFilePath();

	auto loadedConfig = getConfig();

	if (!loadedConfig) {
		return;
	}

	loadedConfig->insert_or_assign("outputDirectoryPath", std::move(newPath));

	std::ofstream file(configPath);

	if (!file.is_open()) {
		return;
	}

	file << *loadedConfig << '\n';
	file.close();
}

std::filesystem::path Config::getOutputDirectoryPath() {
	auto loadedConfig = getConfig();

	if (!loadedConfig) {
		return {};
	}

	if (auto value = (*loadedConfig)["outputDirectoryPath"].value<std::string>()) {
		return std::move(*value);
	}

	return {}; 
}