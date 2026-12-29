#pragma once

#include <filesystem>
#include <string>

enum class LogLevel {
	Info,
	Success,
	Warning,
	Error
};

struct FileResult {
	bool ok;
	LogLevel level;
	std::string message;
};

class FileManager {
  public:
	std::filesystem::path getConfigFolderPath();
	std::filesystem::path getHomePath();

	std::filesystem::path getConfigFilePath();

	std::string getUser();

	std::filesystem::path defaultOutputSubfolder = "Programs/AppImage";

	std::filesystem::path getOutputDirectoryPath();

	FileResult createFolder(const std::filesystem::path& filePath);

	FileResult copyFile(const std::filesystem::path& sourcePath);
	FileResult giveExecPermissions(const std::filesystem::path& filePath);

	FileResult createAppSandboxFolder(const std::filesystem::path& filePath, const std::string& sandboxName);
	FileResult removeAppSandboxFolder(const std::filesystem::path& filePath, const std::string& sandboxName);
	FileResult checkAppSandboxFolderExists(const std::filesystem::path& filePath, const std::string& sandboxName);

	FileResult launchAppImage(const std::filesystem::path& filePath);

	FileResult openAppFolder(const std::filesystem::path& filePath);
	FileResult openFolder(const std::filesystem::path& folderPath);

	FileResult deleteFileOrFolder(const std::filesystem::path& filePath);
	FileResult purgeApp(const std::filesystem::path& filePath);
};