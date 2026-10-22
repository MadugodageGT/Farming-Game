// Platform layer: window, OpenGL context, ImGui and input. Everything game-specific lives in game/.

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <iostream>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include "engine/GLDebug.h"
#include "game/FarmGame.h"
#include "game/Input.h"

namespace
{
	// Events collected by the GLFW callbacks and handed to the game once per frame
	struct PendingInput
	{
		bool leftClick = false;
		int toolSelect = 0;
		bool cycleSeed = false;
		float scroll = 0.0f;
	};

	PendingInput g_Pending;

	void OnError(int code, const char* description)
	{
		std::cout << "[GLFW Error] (" << code << ") " << description << std::endl;
	}

	void OnFramebufferSize(GLFWwindow*, int width, int height)
	{
		glViewport(0, 0, width, height);
	}

	void OnKey(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
	{
		if (action != GLFW_PRESS || ImGui::GetIO().WantTextInput)
			return;

		switch (key)
		{
		case GLFW_KEY_ESCAPE: glfwSetWindowShouldClose(window, GLFW_TRUE); break;
		case GLFW_KEY_1: g_Pending.toolSelect = 1; break;
		case GLFW_KEY_2: g_Pending.toolSelect = 2; break;
		case GLFW_KEY_3: g_Pending.toolSelect = 3; break;
		case GLFW_KEY_C: g_Pending.cycleSeed = true; break;
		}
	}

	void OnMouseButton(GLFWwindow*, int button, int action, int /*mods*/)
	{
		if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS && !ImGui::GetIO().WantCaptureMouse)
			g_Pending.leftClick = true;
	}

	void OnScroll(GLFWwindow*, double /*xoffset*/, double yoffset)
	{
		if (!ImGui::GetIO().WantCaptureMouse)
			g_Pending.scroll += static_cast<float>(yoffset);
	}

	float Axis(GLFWwindow* window, int positiveKey, int negativeKey)
	{
		const float plus = glfwGetKey(window, positiveKey) == GLFW_PRESS ? 1.0f : 0.0f;
		const float minus = glfwGetKey(window, negativeKey) == GLFW_PRESS ? 1.0f : 0.0f;
		return plus - minus;
	}
}

int main()
{
	glfwSetErrorCallback(OnError);

	if (!glfwInit())
		return -1;

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE); // required for core profiles on macOS
#endif

	GLFWwindow* window = glfwCreateWindow(1280, 720, "Farm Game", nullptr, nullptr);
	if (!window)
	{
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1);

	if (!gladLoadGL(glfwGetProcAddress))
	{
		std::cout << "Failed to load OpenGL functions" << std::endl;
		glfwTerminate();
		return -1;
	}
	std::cout << "OpenGL " << glGetString(GL_VERSION) << std::endl;

	// Our callbacks go first. ImGui is initialised afterwards with install_callbacks = true,
	// which chains to ours, so both ImGui and the game see every event.
	glfwSetFramebufferSizeCallback(window, OnFramebufferSize);
	glfwSetKeyCallback(window, OnKey);
	glfwSetMouseButtonCallback(window, OnMouseButton);
	glfwSetScrollCallback(window, OnScroll);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr; // do not write imgui.ini into whatever folder the game was started from
	ImGui::StyleColorsDark();
	ImGui_ImplGlfw_InitForOpenGL(window, true);
	ImGui_ImplOpenGL3_Init("#version 330");

	{
		// Scoped so the game releases its GL objects before the context is destroyed
		FarmGame game;

		int fbWidth = 0, fbHeight = 0;
		glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
		glViewport(0, 0, fbWidth, fbHeight);

		double lastTime = glfwGetTime();
		double lastMouseX = 0.0, lastMouseY = 0.0;
		glfwGetCursorPos(window, &lastMouseX, &lastMouseY);

		while (!glfwWindowShouldClose(window))
		{
			glfwPollEvents();

			glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
			if (fbWidth == 0 || fbHeight == 0) // minimized
			{
				glfwWaitEvents();
				lastTime = glfwGetTime();
				continue;
			}

			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();

			// ---- gather the input for this frame
			FrameInput input;

			const double now = glfwGetTime();
			input.dt = static_cast<float>(std::min(now - lastTime, 0.1)); // clamp so a long stall does not jump the game
			lastTime = now;
			input.aspect = static_cast<float>(fbWidth) / static_cast<float>(fbHeight);

			int winWidth = 0, winHeight = 0;
			glfwGetWindowSize(window, &winWidth, &winHeight);

			double mouseX = 0.0, mouseY = 0.0;
			glfwGetCursorPos(window, &mouseX, &mouseY);
			input.pointerNdcX = static_cast<float>(2.0 * mouseX / winWidth - 1.0);
			input.pointerNdcY = static_cast<float>(1.0 - 2.0 * mouseY / winHeight);
			input.pointerOverUI = io.WantCaptureMouse;

			input.panForward = Axis(window, GLFW_KEY_W, GLFW_KEY_S);
			input.panRight = Axis(window, GLFW_KEY_D, GLFW_KEY_A);
			input.rotate = Axis(window, GLFW_KEY_Q, GLFW_KEY_E);
			input.zoomKeys = Axis(window, GLFW_KEY_Z, GLFW_KEY_X);

			input.orbitHeld = !io.WantCaptureMouse && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
			input.orbitDeltaX = static_cast<float>(mouseX - lastMouseX);
			input.orbitDeltaY = static_cast<float>(mouseY - lastMouseY);
			lastMouseX = mouseX;
			lastMouseY = mouseY;

			input.usePressed = g_Pending.leftClick;
			input.toolSelect = g_Pending.toolSelect;
			input.cycleSeed = g_Pending.cycleSeed;
			input.scroll = g_Pending.scroll;
			g_Pending = PendingInput{};

			// ---- run one frame
			game.Update(input);
			game.Render();
			game.OnImGui();

			ImGui::Render();
			ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

			glfwSwapBuffers(window);
		}
	}

	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}
