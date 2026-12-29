#include "utils.hpp"

#include "fileManager.hpp"

#include <cctype>
#include <print>
#include <utility>

FileManager fileManager;

namespace Console {
void clear() {
	std::print("\033[2J\033[H");
}

void print(const std::string& message) {
	std::print("{}", message);
}

void println(const std::string& message) {
	std::println("{}", message);
}

void printError(const std::string& message) {
	std::print(stderr, "\033[1;31m> ERROR: {}\033[0m\n", message);
}

void printWarning(const std::string& message) {
	std::print("\033[1;33m> WARNING: {}\033[0m\n", message);
}

void printSuccess(const std::string& message) {
	std::print("\033[1;32m> SUCCESS: {}\033[0m\n", message);
}

void printInfo(const std::string& message) {
	std::print("\033[1;34m> INFO: {}\033[0m\n", message);
}

} // namespace Console

namespace Utils {
std::string toLower(std::string input) {
	for (char& character : input) {
		character = static_cast<char>(tolower(static_cast<unsigned char>(character)));
	}

	return input;
}

std::string greeting() {
	std::string user = fileManager.getUser();

	std::string displayName;

	if (!user.empty()) {
		user[0] = static_cast<char>(std::toupper(user[0]));
		displayName = std::move(user);
	} else {
		displayName = "User";
	}

	return "Hello, " + displayName + "!";
}

} // namespace Utils