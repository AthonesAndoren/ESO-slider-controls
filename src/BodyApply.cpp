#include "BodyApply.h"

#include "BodyBones.h"

namespace Athones
{
	namespace
	{
		RE::NiAVObject* FindNode(RE::NiAVObject* a_root, const std::string& a_name)
		{
			return a_root ? a_root->GetObjectByName(RE::BSFixedString(a_name.c_str())) : nullptr;
		}
	}

	bool ApplyToPlayer(const BodyConfig& a_config, const BodyState& a_state)
	{
		const auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return false;
		}
		RE::NiAVObject* root = player->Get3D();
		if (!root) {
			return false;
		}

		for (const auto& b : ComputeBoneScales(a_config, a_state)) {
			if (auto* node = FindNode(root, b.node)) {
				node->local.scale = b.scale;
			} else {
				logger::warn("node not found: {}", b.node);
			}
		}
		return true;
	}

	void ReapplyIfNeeded(const BodyConfig& a_config, const BodyState& a_state)
	{
		const auto player = RE::PlayerCharacter::GetSingleton();
		if (!player) {
			return;
		}
		RE::NiAVObject* root = player->Get3D();
		if (!root) {
			return;
		}

		for (const auto& b : ComputeBoneScales(a_config, a_state)) {
			const auto* node = FindNode(root, b.node);
			if (node && std::fabs(node->local.scale - b.scale) > 0.0005f) {
				ApplyToPlayer(a_config, a_state);
				return;
			}
		}
	}

	void SetVanillaMenuVisible(bool a_visible)
	{
		if (const auto ui = RE::UI::GetSingleton()) {
			if (const auto menu = ui->GetMenu(RE::RaceSexMenu::MENU_NAME)) {
				if (menu->uiMovie) {
					menu->uiMovie->SetVisible(a_visible);
				}
			}
		}
	}
}
