#include "ui/mainWindow.hpp"

#include "config.hpp"
#include "utils.hpp"

#include <array>
#include <filesystem>
#include <gtkmm/filedialog.h>
#include <utility>
#include <vector>

extern Config config;

namespace {
Gtk::Button* createMenuItemButton() {
	auto* button = Gtk::make_managed<Gtk::Button>();
	button->set_hexpand(true);
	button->add_css_class("flat");

	return button;
}

Gtk::Box* createIconButtonBox(std::string iconName, std::string text) {
	auto* box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 6);

	auto* icon = Gtk::make_managed<Gtk::Image>();
	icon->set_from_icon_name(iconName);

	auto* label = Gtk::make_managed<Gtk::Label>(text);

	box->append(*icon);
	box->append(*label);

	return box;
}

Gtk::ListBoxRow* createNavigationRow(std::string iconName, std::string text) {
	auto* navigationRow = Gtk::make_managed<Gtk::ListBoxRow>();
	auto* itemBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL);
	itemBox->set_spacing(12);

	auto* itemIcon = Gtk::make_managed<Gtk::Image>();
	itemIcon->set_from_icon_name(iconName);

	auto* itemLabel = Gtk::make_managed<Gtk::Label>(text);

	itemBox->append(*itemIcon);
	itemBox->append(*itemLabel);

	navigationRow->set_child(*itemBox);

	return navigationRow;
}

Gtk::Separator* createHorizontalSeparator() {
	auto* separator = Gtk::make_managed<Gtk::Separator>(Gtk::Orientation::HORIZONTAL);

	return separator;
}

Gtk::Widget* createEmptyState() {
	auto* emptyBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	emptyBox->set_halign(Gtk::Align::CENTER);
	emptyBox->set_valign(Gtk::Align::CENTER);
	emptyBox->set_margin(16);

	auto* emptyIcon = Gtk::make_managed<Gtk::Image>();
	emptyIcon->set_from_icon_name("folder-open-symbolic");
	emptyIcon->set_pixel_size(40);
	emptyIcon->add_css_class("dim-label");

	auto* emptyTitle = Gtk::make_managed<Gtk::Label>("No AppImages found");
	emptyTitle->add_css_class("heading");

	auto* emptyHint = Gtk::make_managed<Gtk::Label>("Add an AppImage, or try a different search.");
	emptyHint->add_css_class("dim-label");
	emptyHint->add_css_class("caption");
	emptyHint->set_justify(Gtk::Justification::CENTER);
	emptyHint->set_wrap(true);

	emptyBox->append(*emptyIcon);
	emptyBox->append(*emptyTitle);
	emptyBox->append(*emptyHint);

	return emptyBox;
}

// App identity (brand) at the top of the sidebar
Gtk::Box* createBrandBox() {
	auto* brandBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	brandBox->set_margin_top(16);
	brandBox->set_margin_start(16);
	brandBox->set_margin_end(16);

	auto* brandTitleLabel = Gtk::make_managed<Gtk::Label>("PIG");
	brandTitleLabel->add_css_class("title-2");
	brandTitleLabel->set_xalign(0);

	auto* brandSubtitleLabel = Gtk::make_managed<Gtk::Label>("Portable Image Gear");
	brandSubtitleLabel->add_css_class("dim-label");
	brandSubtitleLabel->add_css_class("caption");
	brandSubtitleLabel->set_xalign(0);

	brandBox->append(*brandTitleLabel);
	brandBox->append(*brandSubtitleLabel);
	brandBox->append(*createHorizontalSeparator());

	return brandBox;
}
} // namespace

int MainWindow::launchMainWindow(int argc, char* argv[]) {
	auto app = Gtk::Application::create("com.ryanf.pig");

	return app->make_window_and_run<MainWindow>(argc, argv);
}

MainWindow::MainWindow() {
	// ---- Window ----
	set_title("PIG ~ " + Utils::greeting());
	set_default_size(880, 560);

	// ---- CSS ----
	auto css = Gtk::CssProvider::create();

	css->load_from_data(R"(
    headerbar {
        background: transparent;
        border: none;
        box-shadow: none;
    }

    .sidebar-card,
    .folder-card {
		background-color: mix(@theme_bg_color, white, 0.055);
		color: @theme_text_color;
        border-radius: 12px;
    }

    .navigation-sidebar         { background: transparent; }
    .navigation-sidebar row     { border-radius: 12px; }

    .app-card,
    .app-card row,
	.app-card viewport          { border-radius: 12px; }

    .app-list {
        background-color: @theme_base_color;
    }

    .app-icon-frame {
        padding: 5px;
        border-radius: 8px;
        /* border: 1px solid alpha(@theme_text_color, 0.15); */
        background-color: mix(@theme_bg_color, white, 0.055)
    }

    .portable-badge {
        padding: 1px 6px;
        border-radius: 6px;
        font-weight: 600;
        background-color: mix(@theme_bg_color, white, 0.055)
    }

    .squashfs-badge {
        background-color: alpha(#62a0ea, 0.18);
        border: 1px solid alpha(#62a0ea, 0.35);
        color: mix(@theme_text_color, #62a0ea, 0.25);
    }

    .dwarfs-badge {
        background-color: alpha(#c061cb, 0.18);
        border: 1px solid alpha(#c061cb, 0.35);
        color: mix(@theme_text_color, #c061cb, 0.25);
    }

    .badge-home {
        background-color: alpha(#2ec27e, 0.18);
        border: 1px solid alpha(#2ec27e, 0.35);
        color: mix(@theme_text_color, #2ec27e, 0.25);
    }

    .badge-config {
        background-color: alpha(#ff7800, 0.18);
        border: 1px solid alpha(#ff7800, 0.35);
        color: mix(@theme_text_color, #ff7800, 0.25);
    }

    .toast {
        padding: 10px 16px;
        border-radius: 10px;
        background-color: mix(@theme_bg_color, white, 0.14);
        color: @theme_text_color;
        box-shadow: 0 2px 8px alpha(black, 0.35);
    }
	)");

	Gtk::StyleProvider::add_provider_for_display(Gdk::Display::get_default(), css, GTK_STYLE_PROVIDER_PRIORITY_USER);

	// ---- Header Bar ----
	auto* headerBar = Gtk::make_managed<Gtk::HeaderBar>();

	headerBar->set_show_title_buttons(true);

	// ---- Menu Button ----
	auto* menuButton = Gtk::make_managed<Gtk::MenuButton>();
	menuButton->set_icon_name("open-menu-symbolic");
	menuButton->add_css_class("flat");
	menuButton->set_tooltip_text("Menu");

	auto* menuPopover = Gtk::make_managed<Gtk::Popover>();
	menuPopover->add_css_class("menu");

	auto* menuPopoverBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 2);
	menuPopoverBox->set_margin(8);

	auto* aboutButton = Gtk::make_managed<Gtk::Button>("About");
	aboutButton->add_css_class("flat");

	aboutButton->signal_clicked().connect([this, menuPopover]() {
		showAboutDialog();
		menuPopover->popdown();
	});

	menuPopoverBox->append(*aboutButton);
	menuPopover->set_child(*menuPopoverBox);

	menuButton->set_popover(*menuPopover);

	headerBar->pack_start(*menuButton);

	set_titlebar(*headerBar);

	// ---- Sidebar ----
	navigationList.add_css_class("navigation-sidebar");
	navigationList.set_selection_mode(Gtk::SelectionMode::SINGLE);
	navigationList.set_size_request(192, -1);
	navigationList.set_margin_start(8);
	navigationList.set_margin_end(8);

	stack.add(*createApplicationsPage(), "applications");
	stack.add(*createSettingsPage(), "settings");

	auto* sidebarBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	sidebarBox->add_css_class("sidebar-card");
	sidebarBox->set_margin(16);
	sidebarBox->set_margin_end(0);

	auto* appsNavRow = createNavigationRow("application-x-executable-symbolic", "Applications");
	auto* settingsNavRow = createNavigationRow("preferences-system-symbolic", "Settings");

	navigationList.append(*appsNavRow);
	navigationList.append(*settingsNavRow);

	appsNavRow->set_name("applications");
	settingsNavRow->set_name("settings");

	navigationList.signal_row_selected().connect([this](Gtk::ListBoxRow* row) {
		if (row) {
			stack.set_visible_child(row->get_name());
		}
	});

	navigationList.select_row(*appsNavRow);

	sidebarBox->append(*createBrandBox());
	sidebarBox->append(navigationList);

	// ---- Layout ----
	auto* contentBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
	contentBox->set_hexpand(true);
	contentBox->set_vexpand(true);
	contentBox->append(stack);

	auto* bodyBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL);
	bodyBox->set_hexpand(true);
	bodyBox->set_vexpand(true);
	bodyBox->append(*sidebarBox);
	bodyBox->append(*contentBox);

	auto* rootBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
	rootBox->set_expand(true);
	rootBox->append(*bodyBox);

	toastLabel = Gtk::make_managed<Gtk::Label>();

	toastBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL);
	toastBox->add_css_class("toast");
	toastBox->set_halign(Gtk::Align::CENTER);
	toastBox->set_valign(Gtk::Align::END);
	toastBox->set_margin_bottom(16);
	toastBox->set_can_target(false);
	toastBox->set_visible(false);
	toastBox->append(*toastLabel);

	auto* overlay = Gtk::make_managed<Gtk::Overlay>();
	overlay->set_child(*rootBox);
	overlay->add_overlay(*toastBox);

	set_child(*overlay);
}

Gtk::Widget* MainWindow::createApplicationsPage() {
	auto* applicationsPageBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	applicationsPageBox->set_margin(16);

	auto* toolbarBox = Gtk::make_managed<Gtk::Box>();
	toolbarBox->set_orientation(Gtk::Orientation::HORIZONTAL);
	toolbarBox->set_hexpand(true);
	toolbarBox->set_spacing(12);
	toolbarBox->set_valign(Gtk::Align::CENTER);

	auto* addButton = Gtk::make_managed<Gtk::Button>();
	addButton->set_child(*createIconButtonBox("list-add-symbolic", "Add application"));
	addButton->add_css_class("suggested-action");
	addButton->set_tooltip_text("Add an AppImage file to the default folder");
	addButton->set_halign(Gtk::Align::START);
	addButton->set_valign(Gtk::Align::CENTER);

	auto* refreshButton = Gtk::make_managed<Gtk::Button>();
	refreshButton->set_icon_name("view-refresh-symbolic");
	refreshButton->set_tooltip_text("Refresh the list of installed AppImages");
	refreshButton->set_halign(Gtk::Align::START);
	refreshButton->set_valign(Gtk::Align::CENTER);

	addButton->signal_clicked().connect([this]() {
		showAddNewAppImageDialog();
	});

	refreshButton->signal_clicked().connect([this]() {
		reloadAppList();
	});

	appListBox = Gtk::make_managed<Gtk::ListBox>();
	appListBox->add_css_class("app-list");
	appListBox->set_expand(true);

	appCountLabel = Gtk::make_managed<Gtk::Label>();
	appCountLabel->add_css_class("dim-label");
	appCountLabel->add_css_class("caption");
	appCountLabel->set_xalign(0);

	auto* applicationsTitleLabel = Gtk::make_managed<Gtk::Label>("Applications");
	applicationsTitleLabel->add_css_class("title-1");
	applicationsTitleLabel->set_xalign(0);

	auto* appSearchInput = Gtk::make_managed<Gtk::SearchEntry>();
	appSearchInput->set_placeholder_text("Search applications...");
	appSearchInput->set_size_request(320, -1);
	appSearchInput->set_hexpand(true);
	appSearchInput->set_tooltip_text("Search installed applications");

	appListBox->set_filter_func([appSearchInput](Gtk::ListBoxRow* row) {
		const std::string query = Utils::toLower(appSearchInput->get_text());
		const std::string name = Utils::toLower(row->get_name());

		return name.find(query) != std::string::npos;
	});

	appSearchInput->signal_search_changed().connect([this]() {
		appListBox->invalidate_filter();
	});

	toolbarBox->append(*appSearchInput);
	toolbarBox->append(*refreshButton);
	toolbarBox->append(*addButton);

	appListBox->set_activate_on_single_click(false);

	appListBox->signal_row_activated().connect([this](Gtk::ListBoxRow* row) {
		auto* filePath = static_cast<std::string*>(row->get_data("app-path"));

		FileResult result = fileManager.launchAppImage(*filePath);

		if (!result.ok) {
			showMessage(result.message);
		}

		showResult(result);
	});

	auto* appListScroll = Gtk::make_managed<Gtk::ScrolledWindow>();
	appListScroll->set_child(*appListBox);
	appListScroll->set_policy(Gtk::PolicyType::NEVER, Gtk::PolicyType::AUTOMATIC);
	appListScroll->add_css_class("app-card");
	appListScroll->set_expand(true);

	auto* applicationsHeaderBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 2);
	applicationsHeaderBox->set_hexpand(true);
	applicationsHeaderBox->append(*applicationsTitleLabel);
	applicationsHeaderBox->append(*appCountLabel);

	applicationsPageBox->append(*applicationsHeaderBox);
	applicationsPageBox->append(*toolbarBox);
	applicationsPageBox->append(*appListScroll);

	reloadAppList();

	return applicationsPageBox;
}

void MainWindow::reloadAppList() {
	appListBox->remove_all();
	appListBox->set_placeholder(*createEmptyState());

	std::vector<AppImageMetadata> installedAppImages = discoverInstalledAppImages(fileManager.getOutputDirectoryPath());

	std::string countText = std::to_string(installedAppImages.size()) + (installedAppImages.size() == 1 ? " AppImage installed" : " AppImages installed");

	appCountLabel->set_text(countText);
	appCountLabel->add_css_class("dim-label");
	appCountLabel->set_halign(Gtk::Align::START);

	for (const AppImageMetadata& app : installedAppImages) {
		createAppListItem(app);
	}
}

void MainWindow::createAppListItem(const AppImageMetadata& app) {
	auto* appRow = Gtk::make_managed<Gtk::ListBoxRow>();

	appRow->set_name(app.name);
	appRow->set_data("app-path", new std::string(app.path.string()));

	auto* rowBox = Gtk::make_managed<Gtk::Box>();
	rowBox->set_orientation(Gtk::Orientation::HORIZONTAL);
	rowBox->set_spacing(12);
	rowBox->set_margin(16);

	// Create a vertical box to hold the app name and path
	auto* appDetailsBox = Gtk::make_managed<Gtk::Box>();
	appDetailsBox->set_hexpand(true);
	appDetailsBox->set_orientation(Gtk::Orientation::VERTICAL);
	appDetailsBox->set_halign(Gtk::Align::FILL);
	appDetailsBox->set_valign(Gtk::Align::CENTER);
	appDetailsBox->set_spacing(2);

	// App icon inside a frame
	auto* appIconFrame = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
	appIconFrame->add_css_class("app-icon-frame");
	appIconFrame->set_halign(Gtk::Align::CENTER);
	appIconFrame->set_valign(Gtk::Align::CENTER);

	auto* appIcon = Gtk::make_managed<Gtk::Image>();
	appIcon->set_pixel_size(32);
	appIcon->set_halign(Gtk::Align::CENTER);
	appIcon->set_valign(Gtk::Align::CENTER);
	appIcon->set_from_icon_name("application-x-executable-symbolic");

	if (!app.iconData.empty()) {
		auto bytes = Glib::Bytes::create(app.iconData.data(), app.iconData.size());
		appIcon->set(Gdk::Texture::create_from_bytes(bytes));
	}

	appIconFrame->append(*appIcon);

	auto* appNameLabel = Gtk::make_managed<Gtk::Label>(app.name);
	appNameLabel->add_css_class("heading");
	appNameLabel->set_xalign(0);
	appNameLabel->set_hexpand(true);
	appNameLabel->set_ellipsize(Pango::EllipsizeMode::END);

	auto* portableBadgesBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 4);
	portableBadgesBox->set_halign(Gtk::Align::START);
	portableBadgesBox->set_valign(Gtk::Align::CENTER);
	portableBadgesBox->set_margin_top(4);

	auto* fsTypeBadge = Gtk::make_managed<Gtk::Label>();
	fsTypeBadge->add_css_class("caption");
	fsTypeBadge->add_css_class("portable-badge");

	switch (app.format) {
	case AppImageFormat::SquashFS:
		fsTypeBadge->set_label("SquashFS");
		fsTypeBadge->add_css_class("squashfs-badge");
		fsTypeBadge->set_tooltip_text("This app is running in SquashFS mode.");
		break;
	case AppImageFormat::DwarFS:
		fsTypeBadge->set_label("DwarFS");
		fsTypeBadge->add_css_class("dwarfs-badge");
		fsTypeBadge->set_tooltip_text("This app is running in DwarFS mode.");
		break;
	default:
		fsTypeBadge->set_label("Unknown FS");
		fsTypeBadge->set_tooltip_text("Unknown filesystem format.");
		break;
	}

	portableBadgesBox->append(*fsTypeBadge);

	if (app.hasHomeFolder) {
		auto* homeBadge = Gtk::make_managed<Gtk::Label>(".home");
		homeBadge->add_css_class("caption");
		homeBadge->add_css_class("portable-badge");
		homeBadge->add_css_class("badge-home");
		homeBadge->set_tooltip_text("Portable .home folder active");
		portableBadgesBox->append(*homeBadge);
	}

	if (app.hasConfigFolder) {
		auto* configBadge = Gtk::make_managed<Gtk::Label>(".config");
		configBadge->add_css_class("caption");
		configBadge->add_css_class("portable-badge");
		configBadge->add_css_class("badge-config");
		configBadge->set_tooltip_text("Portable .config folder active");
		portableBadgesBox->append(*configBadge);
	}

	auto* appNameRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 12);
	appNameRow->append(*appNameLabel);

	// Create a "launch" button for the app
	auto* launchButton = Gtk::make_managed<Gtk::Button>();
	launchButton->set_icon_name("media-playback-start-symbolic");
	launchButton->add_css_class("flat");
	launchButton->set_tooltip_text("Launch " + app.name);

	launchButton->signal_clicked().connect([this, filePath = app.path]() {
		FileResult result = fileManager.launchAppImage(filePath);

		if (!result.ok) {
			showMessage(result.message);
		}

		showResult(result);
	});

	// Create a "more" button with a popover menu for additional actions
	auto* moreButton = Gtk::make_managed<Gtk::MenuButton>();
	moreButton->set_icon_name("view-more-symbolic");
	moreButton->set_has_frame(false);
	moreButton->add_css_class("flat");
	moreButton->set_tooltip_text("More options for " + app.name);

	// Create a popover menu for the "more" button
	auto* appActionsPopover = Gtk::make_managed<Gtk::Popover>();
	appActionsPopover->add_css_class("menu");

	auto* appActionMenuLayout = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 2);
	appActionMenuLayout->set_margin(8);

	auto* purgeAppButton = createMenuItemButton();
	purgeAppButton->set_child(*createIconButtonBox("edit-delete-symbolic", "Purge app"));
	purgeAppButton->add_css_class("destructive-action");

	auto* openInFolderButton = createMenuItemButton();
	openInFolderButton->set_child(*createIconButtonBox("folder-open-symbolic", "Open in file manager"));

	auto* createHomeButton = createMenuItemButton();
	auto* createConfigButton = createMenuItemButton();

	if (app.hasHomeFolder) {
		createHomeButton->set_child(*createIconButtonBox("user-trash-symbolic", "Delete .home folder"));
		createHomeButton->add_css_class("destructive-action");
	} else {
		createHomeButton->set_child(*createIconButtonBox("user-home-symbolic", "Create .home folder"));
	}

	if (app.hasConfigFolder) {
		createConfigButton->set_child(*createIconButtonBox("user-trash-symbolic", "Delete .config folder"));
		createConfigButton->add_css_class("destructive-action");
	} else {
		createConfigButton->set_child(*createIconButtonBox("settings-symbolic", "Create .config folder"));
	}

	// Connect button signals to their respective actions
	purgeAppButton->signal_clicked().connect([this, appActionsPopover, filePath = app.path]() {
		appActionsPopover->popdown();

		confirmUninstall(filePath);
	});

	createHomeButton->signal_clicked().connect([this, appActionsPopover, filePath = app.path]() {
		appActionsPopover->popdown();

		toggleSandboxFolder(filePath, "home");
	});

	createConfigButton->signal_clicked().connect([this, appActionsPopover, filePath = app.path]() {
		appActionsPopover->popdown();

		toggleSandboxFolder(filePath, "config");
	});

	openInFolderButton->signal_clicked().connect([this, appActionsPopover, filePath = app.path]() {
		appActionsPopover->popdown();

		showResult(fileManager.openAppFolder(filePath));
	});

	appActionMenuLayout->append(*purgeAppButton);

	appActionMenuLayout->append(*createHorizontalSeparator());

	appActionMenuLayout->append(*openInFolderButton);

	appActionMenuLayout->append(*createHorizontalSeparator());

	appActionMenuLayout->append(*createHomeButton);
	appActionMenuLayout->append(*createConfigButton);

	appActionsPopover->set_child(*appActionMenuLayout);
	moreButton->set_popover(*appActionsPopover);

	// Group the row actions so they stay vertically centered
	auto* rowActionsBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 12);
	rowActionsBox->set_valign(Gtk::Align::CENTER);
	rowActionsBox->append(*launchButton);
	rowActionsBox->append(*moreButton);

	// Add widgets to the row: icon, name/path box, actions
	appDetailsBox->append(*appNameRow);
	appDetailsBox->append(*portableBadgesBox);

	appDetailsBox->set_tooltip_text(app.path.string());

	rowBox->append(*appIconFrame);
	rowBox->append(*appDetailsBox);
	rowBox->append(*rowActionsBox);

	appRow->set_child(*rowBox);

	appListBox->append(*appRow);
}

Gtk::Widget* MainWindow::createSettingsPage() {
	auto* pageContent = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	pageContent->set_margin(16);

	auto* title = Gtk::make_managed<Gtk::Label>("Settings");
	title->add_css_class("title-1");
	title->set_xalign(0);
	pageContent->append(*title);

	auto* storageSection = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);

	// auto* storageTitle = Gtk::make_managed<Gtk::Label>("Storage");
	// storageTitle->add_css_class("title-4");
	// storageTitle->set_xalign(0);

	auto* folderCard = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL);
	folderCard->add_css_class("folder-card");

	auto* folderRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
	folderRow->set_margin(16);

	auto* folderLabel = Gtk::make_managed<Gtk::Label>("Default folder");
	folderLabel->add_css_class("heading");
	folderLabel->set_xalign(0);

	auto* folderHint = Gtk::make_managed<Gtk::Label>("Path where newly added AppImages will be copied. Changing this folder does not move existing files (at least not yet).");
	folderHint->add_css_class("dim-label");
	folderHint->add_css_class("caption");
	folderHint->set_xalign(0);
	folderHint->set_wrap(true);
	folderHint->set_wrap_mode(Pango::WrapMode::WORD);

	auto* folderInputRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 12);

	outputDirectoryEntry = Gtk::make_managed<Gtk::Entry>();
	outputDirectoryEntry->set_text(fileManager.getOutputDirectoryPath().string());
	outputDirectoryEntry->set_placeholder_text(fileManager.getOutputDirectoryPath().string());
	outputDirectoryEntry->set_tooltip_text("Full path to the folder used to store AppImages. Choose where imported AppImages are stored.");
	outputDirectoryEntry->set_hexpand(true);

	outputDirectoryEntry->signal_changed().connect([this]() {
		config.setOutputDirectoryPath(outputDirectoryEntry->get_text());
		reloadAppList();
	});

	auto* openFolderButton = Gtk::make_managed<Gtk::Button>();
	openFolderButton->set_icon_name("folder-symbolic");
	openFolderButton->set_valign(Gtk::Align::CENTER);
	openFolderButton->set_tooltip_text("Open default folder in file manager");

	openFolderButton->signal_clicked().connect([this]() {
		FileResult result = fileManager.openFolder(fileManager.getOutputDirectoryPath());

		if (!result.ok) {
			showMessage(result.message);
		}
	});

	auto* browseButton = Gtk::make_managed<Gtk::Button>();
	browseButton->set_child(*createIconButtonBox("folder-open-symbolic", "Choose folder..."));
	browseButton->set_valign(Gtk::Align::CENTER);
	browseButton->set_tooltip_text("Choose default folder");

	browseButton->signal_clicked().connect([this]() {
		showSelectFolderDialog();
	});

	folderInputRow->append(*outputDirectoryEntry);
	folderInputRow->append(*browseButton);
	folderInputRow->append(*openFolderButton);

	folderRow->append(*folderLabel);
	folderRow->append(*folderHint);
	folderRow->append(*folderInputRow);

	folderCard->append(*folderRow);

	// storageSection->append(*storageTitle);
	storageSection->append(*folderCard);
	pageContent->append(*storageSection);

	auto* scrolled = Gtk::make_managed<Gtk::ScrolledWindow>();
	scrolled->set_child(*pageContent);
	scrolled->set_expand(true);

	return scrolled;
}

void MainWindow::showSelectFolderDialog() {
	auto dialog = Gtk::FileDialog::create();
	dialog->set_title("Select a folder to store AppImages");

	dialog->select_folder(*this, [this, dialog = std::move(dialog)](const Glib::RefPtr<Gio::AsyncResult>& result) {
		try {
			auto folder = dialog->select_folder_finish(result);

			if (!folder) {
				return;
			}

			std::string selectedFolderPath = folder->get_path();

			outputDirectoryEntry->set_text(selectedFolderPath);
		} catch (const Gtk::DialogError& err) {
			// TODO: User clicked Cancel or closed the window
		} catch (const Glib::Error& err) {
			// TODO: Handle Glib error
		}
	});
}

void MainWindow::showAddNewAppImageDialog() {
	auto dialog = Gtk::FileDialog::create();
	dialog->set_title("Select an AppImage file to add");

	auto filters = Gio::ListStore<Gtk::FileFilter>::create();

	auto appImageFilter = Gtk::FileFilter::create();
	appImageFilter->set_name("AppImage files");

	constexpr std::array<const char*, 5> patterns = {"*.AppImage", "*.appimage", "*.Appimage", "*.appImage", "*.APPIMAGE"};

	for (const char* pattern : patterns) {
		appImageFilter->add_pattern(pattern);
	}

	filters->append(appImageFilter);

	dialog->set_filters(filters);
	dialog->set_default_filter(appImageFilter);

	dialog->open(*this, [this, dialog = std::move(dialog)](const Glib::RefPtr<Gio::AsyncResult>& result) {
		try {
			auto file = dialog->open_finish(result);

			std::filesystem::path sourcePath = file->get_path();

			FileResult fileResult = fileManager.copyFile(sourcePath);

			reloadAppList();

			showResult(fileResult);
		} catch (const Gtk::DialogError& error) {
			// TODO: Handle dialog error
		} catch (const Glib::Error& error) {
			// TODO: Handle Glib error
		}
	});
}

void MainWindow::toggleSandboxFolder(const std::filesystem::path& appPath, const std::string& sandboxName) {
	bool exists = fileManager.checkAppSandboxFolderExists(appPath, sandboxName).ok;
	FileResult result = exists ? fileManager.removeAppSandboxFolder(appPath, sandboxName) : fileManager.createAppSandboxFolder(appPath, sandboxName);

	reloadAppList();
	showResult(result);
}

void MainWindow::confirmUninstall(std::filesystem::path appPath) {
	auto dialog = Gtk::AlertDialog::create("Are you sure you want to uninstall " + appPath.filename().string() + "?");
	dialog->set_modal(true);
	dialog->set_buttons({"Cancel", "Uninstall"});
	dialog->set_cancel_button(0);
	dialog->set_default_button(0);

	dialog->choose(*this, [this, dialog = std::move(dialog), appPath = std::move(appPath)](Glib::RefPtr<Gio::AsyncResult>& result) {
		try {
			if (dialog->choose_finish(result) != 1) {
				return;
			}

			FileResult fileResult = fileManager.purgeApp(appPath);

			if (fileResult.ok) {
				reloadAppList();
			}

			showResult(fileResult);
		} catch (const Glib::Error&) {
			// TODO: User closed the dialog or an error occurred
		}
	});
}

void MainWindow::showMessage(const std::string& text) {
	auto dialog = Gtk::AlertDialog::create(text);
	dialog->set_modal(true);
	dialog->show(*this);
}

void MainWindow::showToast(const std::string& text) {
	toastTimeout.disconnect();

	toastLabel->set_text(text);
	toastBox->set_visible(true);

	toastTimeout = Glib::signal_timeout().connect_seconds(
		[this]() {
			toastBox->set_visible(false);
			return false;
		},
		5);
}

void MainWindow::showResult(const FileResult& result) {
	if (result.ok && result.level == LogLevel::Success) {
		showToast(result.message);
	} else {
		showMessage(result.message);
	}
}

void MainWindow::showAboutDialog() {
	auto* aboutDialog = Gtk::make_managed<Gtk::AboutDialog>();
	aboutDialog->set_modal(true);
	aboutDialog->set_hide_on_close(false);
	aboutDialog->set_program_name("PIG ~ Portable Image Gear");
	aboutDialog->set_version("0.0.1");
	aboutDialog->set_comments("A simple AppImage manager for Linux.");
	aboutDialog->set_logo_icon_name("application-x-executable");
	aboutDialog->set_authors({"Ryan Ferreira"});
	aboutDialog->set_website("https://github.com/ryanmferreira/pig-appimage-manager-cpp");
	aboutDialog->set_website_label("GitHub");
	aboutDialog->set_license_type(Gtk::License::LGPL_3_0);

	aboutDialog->present();
}