#pragma once

// Closes the app that owns the window by sending it the message, then waits until its engine, layout
// editor and Settings are gone too, so an installer can replace their files.
void CloseApp(HWND window, UINT message, WPARAM wparam);
