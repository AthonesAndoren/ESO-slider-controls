#pragma once
// Draws the ImGui body panel on top of the game via an IDXGISwapChain::Present hook.
// Hotkey F8 opens/closes it while the character creation menu is open.

#include <string>

namespace Athones::Ui
{
	void Install();                // call once, after the game's renderer exists
	void SetMenuOpen(bool a_open); // RaceSex Menu opened/closed

	std::string SaveState();       // preset text, for the SKSE co-save
	void LoadState(const std::string& a_text);
	void ResetState();
}
