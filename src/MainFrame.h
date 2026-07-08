#pragma once

#include <wx/wx.h>
#include "View3D.h"
#include "PluginManager.h"

class MainFrame : public wxFrame {
public:
	MainFrame();
	~MainFrame();

private:
	View3D* m_view3D;
	wxLogWindow* logger;

	PluginManager pluginManager{};

	wxMenuItem* m_menuDisplayCameras;
	wxMenuItem* m_menuImportModel;
	wxMenuItem* m_menuAnalyze;
	std::unordered_map<int, ICameraLoader*> m_menuToLoader;
	wxMenuItem* m_menuUseOVR;
	wxMenuItem* m_menuLogs;
	wxMenuItem* m_menuAbout;

	wxMenu* m_depthMapSizeMenu;
	wxMenu* m_viewMenu;


	void LoadModel(wxCommandEvent& evt);
	void OnToggleDisplayCameras(wxCommandEvent& evt);
	void OnAnalyzeClicked(wxCommandEvent& evt);
	void OnImportCameras(wxCommandEvent& evt);
	void OnViewModeChanged(wxCommandEvent& evt);
	void ShowLogs(wxCommandEvent& evt);
	void ShowAbout(wxCommandEvent& evt);
};

