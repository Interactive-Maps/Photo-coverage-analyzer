#include <wx/wx.h>
#include "MainFrame.h"

#include <windows.h>
#include <iostream>

class MyApp : public wxApp {
public:
	bool OnInit() override {
		SetAppearance(Appearance::System);
		MainFrame* frame = new MainFrame();
		frame->Show(true);
		return true;
	};
};

wxIMPLEMENT_APP(MyApp);