#include "MainFrame.h"
#include <wx/artprov.h>
#include "PluginManager.h"
#include <assimp/cimport.h> 
#include <wx/busyinfo.h>
#include <wx/aboutdlg.h>
#include "PluginManager.h"
#include <Helpers/Logger.h>

enum {
	ID_DEPTH_128 = wxID_HIGHEST + 1,
	ID_DEPTH_256,
	ID_DEPTH_512,
	ID_DEPTH_1024,
	ID_VISIBILITY,
	ID_GSD
};

MainFrame::MainFrame()
	: wxFrame(nullptr, wxID_ANY, PROJECT_FRIENDLY_NAME, wxDefaultPosition) {
	SetSize(FromDIP(wxSize(900, 600)));
	SetMinSize(FromDIP(wxSize(300, 250)));
	//logger = new wxLogStderr();
	logger = new wxLogWindow(this, "Log", false, false);
	//logger->SetLogLevel(wxLOG_Debug);
	wxLog::SetActiveTarget(logger);

	SetIcon(wxICON(IDI_APP_ICON));

	CreateStatusBar();
	SetStatusText(_("WASD - Move\tLMB-Rotate"));

	pluginManager.LoadPlugins("plugins");

	wxMenuBar* menuBar = new wxMenuBar();

	wxMenu* modelMenu = new wxMenu();

	m_menuImportModel = modelMenu->Append(wxID_ANY, _("Import model\tF1"), _("Import model from the format supported by the Assimp library"));

	wxMenu* camerasMenu = new wxMenu();
	wxMenu* camerasImportMenu = new wxMenu();

	for (ICameraLoader* loader : pluginManager.loaders) {
		wxMenuItem* item = camerasImportMenu->Append(wxID_ANY, loader->GetFormatName());
	
		int id = item->GetId();
		m_menuToLoader[id] = loader;

		Bind(wxEVT_MENU, &MainFrame::OnImportCameras, this, id);
	}

	camerasMenu->AppendSubMenu(camerasImportMenu, _("Import cameras"), _("Import cameras locations and parameters from the supported format")); // \tF2 does not work

	camerasMenu->AppendSeparator();

	m_menuDisplayCameras = camerasMenu->AppendCheckItem(wxID_ANY, _("Draw cameras"), _("Toggle camera visualization"));
	m_menuDisplayCameras->Check(true);

	wxMenu* analyzeMenu = new wxMenu();
	m_depthMapSizeMenu = new wxMenu();

	m_menuAnalyze = analyzeMenu->Append(wxID_ANY, _("Start analysis\tF3"), _("Analyze photo coverage for the imported model"));
	m_depthMapSizeMenu->AppendRadioItem(ID_DEPTH_128, "128x128");
	m_depthMapSizeMenu->AppendRadioItem(ID_DEPTH_256, "256x256");
	m_depthMapSizeMenu->AppendRadioItem(ID_DEPTH_512, "512x512");
	m_depthMapSizeMenu->AppendRadioItem(ID_DEPTH_1024, "1024x1024")->Check(true);

	analyzeMenu->AppendSeparator();
	analyzeMenu->AppendSubMenu(m_depthMapSizeMenu, _("Depth map size"), _("Affects the accuracy of calculations. The higher the resolution, the greater the demand for RAM and VRAM"));
	m_menuUseOVR = analyzeMenu->AppendCheckItem(wxID_ANY, _("Use OVR multiview"), _("Render multiple depth maps simultaneously. May not work correctly with some GPUs"));
	//m_menuUseOVR->Check(true); // TODO: It does not always work

	m_viewMenu = new wxMenu();
	m_viewMenu->AppendRadioItem(ID_VISIBILITY, _("Show vertex visibility"));
	m_viewMenu->AppendRadioItem(ID_GSD, _("Show GSD"));

	wxMenu* helpMenu = new wxMenu();
	m_menuLogs = helpMenu->Append(wxID_ANY, _("Open logs"));
	m_menuAbout = helpMenu->Append(wxID_ANY, _("About"));

	menuBar->Append(modelMenu, _("Model"));
	menuBar->Append(camerasMenu, _("Cameras"));
	menuBar->Append(analyzeMenu, _("Analyze"));
	menuBar->Append(m_viewMenu, _("View"));
	menuBar->Append(helpMenu, _("Help"));

	SetMenuBar(menuBar);

	Bind(wxEVT_MENU, &MainFrame::LoadModel, this, m_menuImportModel->GetId());
	Bind(wxEVT_MENU, &MainFrame::OnToggleDisplayCameras, this, m_menuDisplayCameras->GetId());
	Bind(wxEVT_MENU, &MainFrame::OnAnalyzeClicked, this, m_menuAnalyze->GetId());
	Bind(wxEVT_MENU, &MainFrame::OnViewModeChanged, this, ID_VISIBILITY, ID_GSD);
	Bind(wxEVT_MENU, &MainFrame::ShowLogs, this, m_menuLogs->GetId());
	Bind(wxEVT_MENU, &MainFrame::ShowAbout, this, m_menuAbout->GetId());


	m_view3D = new View3D(this);
}

void MainFrame::LoadModel(wxCommandEvent& evt) {
	aiString extList;
	aiGetExtensionList(&extList);

	wxString assimpWildcard = wxString::FromUTF8(extList.C_Str());
	wxFileDialog openFileDialog(
		this,
		_("3D model file"),
		"",
		"",
		_("Formats supported by Assimp (") + assimpWildcard + ")|" + assimpWildcard +
		"|" + _("All files (*.*)|*.*"),
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);

	if (openFileDialog.ShowModal() == wxID_CANCEL)
		return;

	wxBusyInfo wait(_("Please wait, importing..."));
	wxString path = openFileDialog.GetPath();
	m_view3D->model = std::make_unique<Model>(path.ToStdString());
	m_view3D->Refresh(false);
	SetStatusText(_("Model imported"));
}

void MainFrame::OnToggleDisplayCameras(wxCommandEvent& evt) {
	bool checked = m_menuDisplayCameras->IsChecked();
	m_view3D->drawCameras = checked;
	m_view3D->Refresh(false);
}

void MainFrame::OnAnalyzeClicked(wxCommandEvent& evt) {
	if (m_view3D == nullptr) return;

	int size = 1024;

	if (m_depthMapSizeMenu->IsChecked(ID_DEPTH_128))  size = 128;
	if (m_depthMapSizeMenu->IsChecked(ID_DEPTH_256))  size = 256;
	if (m_depthMapSizeMenu->IsChecked(ID_DEPTH_512))  size = 512;
	if (m_depthMapSizeMenu->IsChecked(ID_DEPTH_1024)) size = 1024;


	bool error = false;
	Log::Info("Analyze strart");
	m_view3D->Analyze(error, size, m_menuUseOVR->IsChecked());
	m_view3D->Refresh(false);
	if (!error) SetStatusText(_("Analysis done"));
	Log::Info("Analyze done");
}

void MainFrame::OnImportCameras(wxCommandEvent& evt) {
	if (!m_view3D->model) {
		wxMessageBox(
			_("Please import the model first.\n\nThe imported model will be centred for visualisation purposes, so there is a need to apply the same translation to the cameras."),
			_("Error"),
			wxOK | wxICON_ERROR
		);
		return;
	}

	int id = evt.GetId();

	auto it = m_menuToLoader.find(id);
	if (it == m_menuToLoader.end())
		return;

	ICameraLoader* loader = it->second;

	wxFileDialog openFileDialog(
		this,
		"",
		"",
		"",
		loader->GetFileTypeWildcard() + _("All files (*.*)|*.*"),
		wxFD_OPEN | wxFD_FILE_MUST_EXIST
	);

	if (openFileDialog.ShowModal() == wxID_CANCEL)
		return;

	wxBusyInfo wait("Please wait, importing...");
	wxString path = openFileDialog.GetPath();

	auto cameras = loader->Load(path.ToStdString(), m_view3D->model->modelOrigin);
	m_view3D->camerasGroup = std::make_unique<CamerasGroup>(cameras);

	m_view3D->Refresh(false);
	SetStatusText(_("Cameras imported"));
}

void MainFrame::OnViewModeChanged(wxCommandEvent& evt) {
	bool useGSD = (evt.GetId() == ID_GSD);
	m_view3D->Colorize(useGSD);
	m_view3D->Refresh(false);
}

MainFrame::~MainFrame() {
	wxLog::SetActiveTarget(nullptr);
	delete logger;
}

void MainFrame::ShowLogs(wxCommandEvent& evt) {
	logger->Show();
}

void MainFrame::ShowAbout(wxCommandEvent& evt) {
	wxAboutDialogInfo info;

	info.SetName(PROJECT_FRIENDLY_NAME);
	info.SetVersion(PROJECT_VERSION);
	info.SetCopyright("Interactive Maps (C) 2026");
	info.SetWebSite("https://interactivemaps.xyz");
	info.AddDeveloper("Krzysztof Kwiatkowski");

	wxAboutBox(info);
}