#pragma once

// Everything the game needs to know about the player for one frame.
// main.cpp fills this in from GLFW, so the game code never calls GLFW itself.
// A touch-screen version for Android would just fill in the same struct.
struct FrameInput
{
	float dt = 0.0f;               // seconds since the previous frame
	float aspect = 16.0f / 9.0f;   // framebuffer width / height

	// Pointer position in normalized device coordinates: x and y in [-1, 1], +y is up
	float pointerNdcX = 0.0f;
	float pointerNdcY = 0.0f;
	bool pointerOverUI = false;    // true while the cursor is on an ImGui window

	// Camera controls that are held down
	float panRight = 0.0f;         // -1..1
	float panForward = 0.0f;       // -1..1
	float rotate = 0.0f;           // -1..1, positive = counter-clockwise
	float zoomKeys = 0.0f;         // -1..1, positive = zoom in
	float scroll = 0.0f;           // mouse wheel steps this frame, positive = zoom in
	bool orbitHeld = false;        // orbit button is down
	float orbitDeltaX = 0.0f;      // pointer movement in pixels since the previous frame
	float orbitDeltaY = 0.0f;

	// One-shot events: true for exactly one frame
	bool usePressed = false;       // use the current tool on the tile under the pointer
	int toolSelect = 0;            // 0 = no change, 1 = hoe, 2 = plant, 3 = harvest
	bool cycleSeed = false;        // switch to the next seed
};
