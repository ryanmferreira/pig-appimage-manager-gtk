#pragma once

#include "fileManager.hpp"

#include <filesystem>
#include <optional>
#include <string>
#include <toml++/toml.hpp>

class Config {
  public:
	FileResult createConfigFile();
	std::optional<toml::table> getConfig();

	void setOutputDirectoryPath(std::string newPath);
	std::filesystem::path getOutputDirectoryPath();
};