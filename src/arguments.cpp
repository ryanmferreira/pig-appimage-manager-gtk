#include "arguments.hpp"

#include "discoverApps.hpp"
#include "fileManager.hpp"
#include "utils.hpp"

#include <array>
#include <filesystem>
#include <string>
#include <string_view>

using namespace Console;

extern FileManager fileManager;

void handleHelp() {
	Console::print("\n> Available commands:\n"
				   " help          - Display this help message\n"
				   " copy <source> - Copy a file to the default folder\n"
				   " open <file>   - Open a file\n"
				   " show          - Display installed apps.\n"
				   " delete <file> - Delete a file\n"
				   " home <file>   - Create a .home folder for the specified app\n"
				   " version	   - Display the version of the program\n");
}

void handleInvalidCommand() {
	Console::printError("You typed an invalid command.");
}
void handleVersion() {
	Console::print("PIG AppImage Manager v0.1.0\n");
}

void validateArguments(int argc, char* argv[]) {
	constexpr std::array<std::string_view, 11> validCommands = {"copy", "open", "home", "delete", "show", "help", "--help", "-h", "version", "--version", "-v"};

	bool isValidCommand = false;

	for (std::string_view cmd : validCommands) {
		if (cmd == argv[1]) {
			isValidCommand = true;
			break;
		}
	}

	if (!isValidCommand) {
		handleInvalidCommand();
		handleHelp();
		return;
	}

	std::string command = argv[1];

	if (command == "help" || command == "--help" || command == "-h") {
		handleHelp();
		return;
	} else if (command == "show") {
		listInstalledAppImages();
		return;
	} else if (command == "version" || command == "--version" || command == "-v") {
		handleVersion();
		return;
	}

	if (argc < 3) {
		Console::printError(command + " requires a file path.");
		Console::printInfo("Usage: pig " + command + " <path>");
		return;
	}

	std::filesystem::path targetPath = argv[2];

	if (command == "copy") {
		Console::println("\n> Adding file to apps folder...");
		fileManager.copyFile(targetPath);
	} else if (command == "open") {
		fileManager.launchAppImage(targetPath);
	} else if (command == "delete") {
		fileManager.purgeApp(targetPath);
	} else if (command == "home") {
		fileManager.createAppSandboxFolder(targetPath, "home");
	}
}