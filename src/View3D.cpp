#include "View3D.h"
#include <glm/gtc/type_ptr.hpp>
#include <wx/busyinfo.h>
#include <wx/dcclient.h>
#include <wx/dcmemory.h>
#include <wx/image.h>
#include "Helpers/Logger.h"

#include "shader.vs.h"
#include "shader.fs.h"
#include "line.vs.h"
#include "line.fs.h"
#include "gradient.vs.h"
#include "gradient.fs.h"
#include "text.vs.h"
#include "text.fs.h"

wxBEGIN_EVENT_TABLE(View3D, wxGLCanvas)
EVT_PAINT(View3D::OnPaint)
EVT_SIZE(View3D::OnResize)
EVT_MOTION(View3D::OnMouseMove)
EVT_KEY_DOWN(View3D::OnKeyDown)
EVT_KEY_UP(View3D::OnKeyUp)
EVT_LEFT_DOWN(View3D::OnLeftDown)
EVT_LEFT_UP(View3D::OnLeftUp)
EVT_TIMER(wxID_ANY, View3D::OnMovementTimer)
wxEND_EVENT_TABLE()

GLuint CreateAxesVAO() {
	GLuint vao, vbo;
	glGenVertexArrays(1, &vao);
	glGenBuffers(1, &vbo);

	glBindVertexArray(vao);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);

	constexpr float LENGTH = 10000.0f;

	constexpr glm::vec3 lines[6] = {
		// X axis (red)
		glm::vec3(-LENGTH, 0, 0), glm::vec3(LENGTH, 0, 0),

		// Y axis (green)
		glm::vec3(0, -LENGTH, 0), glm::vec3(0, LENGTH, 0),


		// Z axis (blue)
		glm::vec3(0, 0, -LENGTH), glm::vec3(0, 0, LENGTH)
	};

	glBufferData(GL_ARRAY_BUFFER, 6 * sizeof(glm::vec3), lines, GL_STATIC_DRAW);

	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

	glBindVertexArray(0);
	return vao;
}

View3D::View3D(wxWindow* parent)
	: wxGLCanvas(parent) {
	wxGLContextAttrs ctxAttrs;
	ctxAttrs.CoreProfile().OGLVersion(4, 3).EndList();
	m_context = new wxGLContext(this, nullptr, &ctxAttrs);
	SetCurrent(*m_context);

	if (!gladLoadGL()) {
		wxLogError("Failed to load OpenGL via GLAD.");
		return;
	}

	Log::Info(std::format("GL_VENDOR: {}", reinterpret_cast<const char*>(glGetString(GL_VENDOR))));
	Log::Info(std::format("GL_RENDERER: {}", reinterpret_cast<const char*>(glGetString(GL_RENDERER))));
	Log::Info(std::format("GL_VERSION: {}", reinterpret_cast<const char*>(glGetString(GL_VERSION))));
	Log::Info(std::format("GL_SHADING_LANGUAGE_VERSION: {}", reinterpret_cast<const char*>(glGetString(GL_SHADING_LANGUAGE_VERSION))));
	Log::Info(std::format("GL_OVR_multiview: {}", GLAD_GL_OVR_multiview));
	Log::Info(std::format("GL_OVR_multiview2: {}", GLAD_GL_OVR_multiview2));
	int maxViews = 0;
	glGetIntegerv(GL_MAX_VIEWS_OVR, &maxViews);
	Log::Info(std::format("GL_MAX_VIEWS_OVR: {}", maxViews));

	glEnable(GL_DEPTH_TEST);

	coverageAnalyzer = std::make_unique<CameraCoverageAnalyzer>();

	camerasGroup = std::make_unique<CamerasGroup>();

	movementTimer.SetOwner(this, wxID_ANY);

	InitScene();
	InitGradient();

	SetWindowStyleFlag(wxWANTS_CHARS);
	SetFocus();
}

void View3D::InitScene() {
	camera = { glm::vec3(10.0f, 10.0f, 10.0f), glm::vec3(0.0f, 1.0f, 0.0f), -135.0f, -30.0f };
	projection = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 1000.0f);

	shaderProgram = Shader();
	//shaderProgram.addShaderFromFile(GL_VERTEX_SHADER, "Shaders/shader.vs");
	shaderProgram.addShaderFromSource(GL_VERTEX_SHADER, shader_vs);
	//shaderProgram.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/shader.fs");
	shaderProgram.addShaderFromSource(GL_FRAGMENT_SHADER, shader_fs);
	shaderProgram.link();

	lineShader = Shader();
	//lineShader.addShaderFromFile(GL_VERTEX_SHADER, "Shaders/line.vs");
	lineShader.addShaderFromSource(GL_VERTEX_SHADER, line_vs);
	//lineShader.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/line.fs");
	lineShader.addShaderFromSource(GL_FRAGMENT_SHADER, line_fs);
	lineShader.link();
	axesVAO = CreateAxesVAO();
}

void View3D::UpdateCamera() {
	if (keys['W']) camera.ProcessKeyboard(FORWARD, deltaTime);
	if (keys['S']) camera.ProcessKeyboard(BACKWARD, deltaTime);
	if (keys['A']) camera.ProcessKeyboard(LEFT, deltaTime);
	if (keys['D']) camera.ProcessKeyboard(RIGHT, deltaTime);

	view = camera.GetViewMatrix();
}

void View3D::DrawAxes(Shader& shader) {
	glBindVertexArray(axesVAO);

	// In geodesic system
	// X - red
	lineShader.setVec3("color", glm::vec3(1, 0, 0));
	glDrawArrays(GL_LINES, 0, 2);

	// Y - yellow
	lineShader.setVec3("color", glm::vec3(0, 0, 1));
	glDrawArrays(GL_LINES, 2, 2);

	// Z - blue
	lineShader.setVec3("color", glm::vec3(0, 1, 0));
	glDrawArrays(GL_LINES, 4, 2);
}

void View3D::DrawScene() {
	lineShader.use();
	lineShader.setMat4("view", glm::value_ptr(view));
	lineShader.setMat4("projection", glm::value_ptr(projection));

	if (drawCameras) camerasGroup->Draw(lineShader);

	DrawAxes(lineShader);

	shaderProgram.use();
	shaderProgram.setMat4("view", glm::value_ptr(view));
	shaderProgram.setMat4("projection", glm::value_ptr(projection));
	glm::mat4 modelX = glm::mat4(1.0f);
	//modelX = glm::scale(modelX, glm::vec3(0.01f, 0.01f, 0.01f));
	shaderProgram.setMat4("model", glm::value_ptr(modelX));
	if (model != nullptr) model->Draw(shaderProgram);
}

void View3D::Analyze(bool& error, int depthMapSize, bool useOVR) {
	error = true;
	if (model == nullptr) {
		wxMessageBox(
			_("Please import the model first."),
			_("Error"),
			wxOK | wxICON_ERROR
		);
		return;
	}
	if (camerasGroup->cameras.size() <= 0) {
		wxMessageBox(
			_("Please import cameras first."),
			_("Error"),
			wxOK | wxICON_ERROR
		);
		return;
	}
	coverageAnalyzer->DEPTH_H = depthMapSize;
	coverageAnalyzer->DEPTH_W = depthMapSize;
	wxBusyInfo wait(_("Please wait, analyzing..."));
	coverageAnalyzer->analyze(*model, camerasGroup->cameras, useOVR);
	glViewport(0, 0, m_width, m_height);
	error = false;
}

void View3D::Colorize(int mode) {
	coverageAnalyzer->mode = mode;
	coverageAnalyzer->colorize(*model);
}

void View3D::OnLeftDown(wxMouseEvent& e) {
	rotating = true;

	savedMouseX = e.GetX();
	savedMouseY = e.GetY();

	SetCursor(wxCursor(wxCURSOR_BLANK));

	WarpPointer(m_width / 2, m_height / 2);

	CaptureMouse();
}

void View3D::OnLeftUp(wxMouseEvent& e) {
	rotating = false;

	SetCursor(wxNullCursor);

	WarpPointer(savedMouseX, savedMouseY);

	if (HasCapture())
		ReleaseMouse();
}

void View3D::OnKeyDown(wxKeyEvent& e) {
	int key = e.GetKeyCode();
	if (key < 1024)
		keys[key] = true;

	if (key == 'W' || key == 'A' || key == 'S' || key == 'D') {
		if (!movementTimer.IsRunning()) {
			lastFrame = wxGetUTCTimeMillis().ToDouble() / 1000.0;
			movementTimer.Start(16); // ~60 FPS
		}
	}
	Refresh(false);
}

void View3D::OnKeyUp(wxKeyEvent& e) {
	int key = e.GetKeyCode();
	if (key < 1024)
		keys[key] = false;
	if (!keys['W'] && !keys['A'] && !keys['S'] && !keys['D']) {
		if (movementTimer.IsRunning())
			movementTimer.Stop();
	}
	Refresh(false);
}

void View3D::OnMouseMove(wxMouseEvent& e) {
	if (!rotating)
		return;

	int x = e.GetX();
	int y = e.GetY();

	int centerX = m_width / 2;
	int centerY = m_height / 2;

	if (x == centerX && y == centerY)
		return;

	float xoffset = x - centerX;
	float yoffset = centerY - y;

	camera.ProcessMouseMovement(xoffset, yoffset);

	WarpPointer(centerX, centerY);
	Refresh(false);
}

void View3D::Render() {
	double currentFrame = wxGetUTCTimeMillis().ToDouble() / 1000.0;
	deltaTime = currentFrame - lastFrame;
	lastFrame = currentFrame;

	SetCurrent(*m_context);

	glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	UpdateCamera();

	DrawScene();
	DrawOverlay();

	SwapBuffers();
}

void View3D::OnPaint(wxPaintEvent& event) {
	wxPaintDC dc(this);
	Render();
}

void View3D::OnResize(wxSizeEvent& event) {
	GetClientSize(&m_width, &m_height);
	if (m_height == 0)
		m_height = 1;
	glViewport(0, 0, m_width, m_height);
	projection = glm::perspective(glm::radians(45.0f), static_cast<float>(m_width) / static_cast<float>(m_height), 0.1f, 1000.0f);

	Refresh(); // Trigger a paint event to redraw the scene.
}

void View3D::OnMovementTimer(wxTimerEvent& event) {
	Refresh(false);
}

GLuint View3D::CreateTextTexture(const std::string& text, int fontSize) {
	wxBitmap bitmap(100, 100, 24);
	wxMemoryDC dc(bitmap);
	dc.SetBackground(*wxBLACK_BRUSH);
	dc.Clear();
	dc.SetTextForeground(*wxWHITE);
	wxFont font(wxFontInfo(fontSize).Bold());
	dc.SetFont(font);
	dc.DrawText(text, 0, 0);

	wxImage image = bitmap.ConvertToImage();

	unsigned char* data = image.GetData();
	int width = image.GetWidth();
	int height = image.GetHeight();

	unsigned char* alpha = new unsigned char[width * height];
	for (int i = 0; i < width * height; i++) {
		unsigned char r = data[i * 3];
		unsigned char g = data[i * 3 + 1];
		unsigned char b = data[i * 3 + 2];
		alpha[i] = (unsigned char)(0.299f * r + 0.587f * g + 0.114f * b);
	}

	GLuint texture;
	glGenTextures(1, &texture);
	glBindTexture(GL_TEXTURE_2D, texture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, alpha);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glBindTexture(GL_TEXTURE_2D, 0);

	delete[] alpha;

	return texture;
}

void View3D::InitGradient() {
	unsigned int indices[] = { 0,1,2, 2,3,0 };
	glGenVertexArrays(1, &gradientVAO);
	glGenBuffers(1, &gradientVBO);
	glGenBuffers(1, &gradientEBO);

	glBindVertexArray(gradientVAO);

	glBindBuffer(GL_ARRAY_BUFFER, gradientVBO);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gradientEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

	glBindVertexArray(0);

	gradientShader = Shader();
	//gradientShader.addShaderFromFile(GL_VERTEX_SHADER, "Shaders/gradient.vs");
	gradientShader.addShaderFromSource(GL_VERTEX_SHADER, gradient_vs);
	//gradientShader.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/gradient.fs");
	gradientShader.addShaderFromSource(GL_FRAGMENT_SHADER, gradient_fs);
	gradientShader.link();

	maxTextTexture = CreateTextTexture("max", FONT_SIZE);
	minTextTexture = CreateTextTexture("0", FONT_SIZE);

	textShader = Shader();
	//textShader.addShaderFromFile(GL_VERTEX_SHADER, "Shaders/text.vs");
	textShader.addShaderFromSource(GL_VERTEX_SHADER, text_vs);
	//textShader.addShaderFromFile(GL_FRAGMENT_SHADER, "Shaders/text.fs");
	textShader.addShaderFromSource(GL_FRAGMENT_SHADER, text_fs);
	textShader.link();
}

void View3D::DrawGradient() {
	if (this->coverageAnalyzer->mode == 0 && this->coverageAnalyzer->maxVis != -1)
		maxTextTexture = CreateTextTexture(std::to_string(coverageAnalyzer->maxVis), FONT_SIZE);
	else if (this->coverageAnalyzer->mode == 1 && this->coverageAnalyzer->maxGSD != -1.f)
		maxTextTexture = CreateTextTexture(std::format("{:.2f}", coverageAnalyzer->maxGSD), FONT_SIZE);

	float x0 = m_width - 30.0f;   // left side, from right
	float x1 = m_width - 10.0f;   // right side, from right
	float y0 = 40.0f;            // from bottom
	float y1 = m_height - 40.0f;   // from top

	float vertices[] = {
		x0, y0, // left bottom
		x1, y0, // right bottom
		x1, y1, // right top
		x0, y1  // left top
	};

	glBindVertexArray(gradientVAO);
	glBindBuffer(GL_ARRAY_BUFFER, gradientVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);

	unsigned int textIndices[] = {
		0,1,2, 2,3,0,
		4,5,6, 6,7,4
	};

	if (textVAO == 0) {
		glGenVertexArrays(1, &textVAO);
		glGenBuffers(1, &textVBO);
		glGenBuffers(1, &textEBO);
	}

	glBindVertexArray(textVAO);
	glBindBuffer(GL_ARRAY_BUFFER, textVBO);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, textEBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(textIndices), textIndices, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
	glEnableVertexAttribArray(1);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	gradientShader.use();
	glm::mat4 ortho = glm::ortho(0.0f, (float)m_width, 0.0f, (float)m_height);
	gradientShader.setMat4("projection", glm::value_ptr(ortho));
	if (coverageAnalyzer->mode == 0) {
		gradientShader.setFloat("yMin", y0);
		gradientShader.setFloat("yMax", y1);
	}
	else {
		gradientShader.setFloat("yMin", y1);
		gradientShader.setFloat("yMax", y0);
	}
	glBindVertexArray(gradientVAO);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
	glBindVertexArray(0);
}

void View3D::DrawText() {
	textShader.use();
	glm::mat4 ortho = glm::ortho(0.0f, (float)m_width, 0.0f, (float)m_height);
	textShader.setMat4("projection", glm::value_ptr(ortho));

	int texW, texH;
	glBindTexture(GL_TEXTURE_2D, maxTextTexture);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &texW);
	glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &texH);

	float drawH = FONT_SIZE; // px
	float drawW = drawH * ((float)texW / (float)texH);

	//int textW, textH;
	//dc.GetTextExtent("max", &textW, &textH);

	float xMax = m_width - drawW - 35.0f;
	float yMax = m_height - 40.0f - drawH;

	float xMin = m_width - drawW - 20.0f;
	float yMin = 40.0f - drawH / 2.f;


	// Quad
	float textVertices[] = {
		// MAX
		xMax,       yMax,        0.0f, 1.0f,
		xMax + drawW, yMax,        1.0f, 1.0f,
		xMax + drawW, yMax + drawH,  1.0f, 0.0f,
		xMax,       yMax + drawH,  0.0f, 0.0f,

		// MIN
		xMin,       yMin,        0.0f, 1.0f,
		xMin + drawW, yMin,        1.0f, 1.0f,
		xMin + drawW, yMin + drawH,  1.0f, 0.0f,
		xMin,       yMin + drawH,  0.0f, 0.0f
	};

	glBufferData(GL_ARRAY_BUFFER, sizeof(textVertices), textVertices, GL_DYNAMIC_DRAW);

	glBindVertexArray(textVAO);

	// Max text
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, maxTextTexture);
	textShader.setInt("text", 0);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)0);

	// Min text
	glBindTexture(GL_TEXTURE_2D, minTextTexture);
	glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, (void*)(6 * sizeof(unsigned int)));

	glBindVertexArray(0);
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}


void View3D::DrawOverlay() {
	DrawGradient();
	DrawText();
	
}
