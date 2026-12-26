#pragma once

#include "discoverApps.hpp"
#include "fileManagement.hpp"

#include <filesystem>
#include <gtkmm.h>
#include <string>

extern FileManagement fileManager;

class MainWindow : public Gtk::Window {
  public:
	MainWindow();

	Gtk::Widget* createApplicationsPage();
	Gtk::Widget* createSettingsPage();

	Gtk::Stack stack;

	Gtk::ListBox navigationList;
	Gtk::ListBox* appListBox = nullptr;

	Gtk::Label* appCountLabel = nullptr;

	Gtk::Entry* outputDirectoryEntry = nullptr;

	static int launchMainWindow(int argc, char* argv[]);

	void createAppListItem(const AppImageMetadata& app);
	void reloadAppList();

	void showAboutDialog();

	void showAddNewAppImageDialog();
	void showSelectFolderDialog();

	void confirmUninstall(const std::filesystem::path& appPath);
	void showMessage(const std::string& text);

	void toggleSandboxFolder(const std::filesystem::path& appPath, const std::string& folderName);
};