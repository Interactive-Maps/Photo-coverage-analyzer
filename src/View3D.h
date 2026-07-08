#pragma once

#include "glad/glad.h"
#include <wx/wx.h>
#include <wx/glcanvas.h>
#include "Helpers/MainCamera.h"
#include <glm/glm.hpp>
#include "Helpers/Shader.h"
#include "Helpers/Model.h"
#include "CamerasGroup.h"
#include "CameraCoverageAnalyzer.h"

class View3D : public wxGLCanvas {
public:
	bool drawCameras = true;

	std::unique_ptr<Model> model = nullptr;

	std::unique_ptr<CamerasGroup> camerasGroup = nullptr;

	View3D(wxWindow* parent);
	void Render();
	void Analyze(bool& error, int depthMapSize = 1024, bool useOVR = false);
	void Colorize(int mode);

private:
	std::unique_ptr<CameraCoverageAnalyzer> coverageAnalyzer = nullptr;
	wxGLContext* m_context;

	wxTimer movementTimer;

	Shader shaderProgram;
	Shader lineShader;
	Shader gradientShader;
	Shader textShader;
	GLuint axesVAO;
	GLuint gradientVAO = 0, gradientVBO = 0, gradientEBO = 0;
	GLuint textVAO = 0, textVBO = 0, textEBO = 0;
	GLuint maxTextTexture = 0, minTextTexture = 0;

	MainCamera camera;
	glm::mat4 view;
	glm::mat4 projection;

	double deltaTime = 0;
	double lastFrame = 0;

	int m_width, m_height;

	bool keys[1024] = { false };

	bool rotating = false;
	int savedMouseX = 0, savedMouseY = 0;

	const int FONT_SIZE = 32;

	void InitGradient();
	void DrawGradient();
	void DrawText();
	void DrawOverlay();
	void DrawAxes(Shader& shader);
	GLuint CreateTextTexture(const std::string& text, int fontSize);

	void InitScene();

	void OnPaint(wxPaintEvent& event);

	void OnResize(wxSizeEvent& event);

	void OnMouseMove(wxMouseEvent& event);
	void OnKeyDown(wxKeyEvent& event);
	void OnKeyUp(wxKeyEvent& event);
	void OnLeftDown(wxMouseEvent& event);
	void OnLeftUp(wxMouseEvent& event);
	void OnMovementTimer(wxTimerEvent& event);

	void UpdateCamera();
	void DrawScene();


	wxDECLARE_EVENT_TABLE();
};