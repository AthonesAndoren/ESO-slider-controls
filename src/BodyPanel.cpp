#include "BodyPanel.h"

#include <algorithm>
#include <cmath>

namespace Athones
{
	namespace
	{
		constexpr ImU32 kText = IM_COL32(205, 200, 185, 255);
		constexpr ImU32 kDim = IM_COL32(140, 138, 130, 255);
		constexpr ImU32 kLine = IM_COL32(110, 108, 100, 255);
		constexpr ImU32 kAccent = IM_COL32(150, 215, 215, 255);
		constexpr ImU32 kTriFill = IM_COL32(12, 20, 24, 200);

		constexpr ImU32 kSkinPalette[kSkinColorCount] = {
			IM_COL32(244, 214, 190, 255), IM_COL32(236, 200, 170, 255), IM_COL32(226, 186, 152, 255),
			IM_COL32(214, 170, 132, 255), IM_COL32(198, 152, 114, 255), IM_COL32(180, 134, 98, 255),
			IM_COL32(160, 118, 86, 255), IM_COL32(140, 100, 72, 255), IM_COL32(120, 84, 60, 255),
			IM_COL32(100, 70, 52, 255), IM_COL32(80, 56, 42, 255), IM_COL32(60, 42, 32, 255)
		};

		// Padlock toggle. Returns true when clicked.
		bool LockIcon(const char* a_id, bool& a_locked, ImVec2 a_pos, float a_size)
		{
			ImGui::SetCursorScreenPos(a_pos);
			ImGui::InvisibleButton(a_id, ImVec2(a_size, a_size));
			const bool clicked = ImGui::IsItemClicked();
			if (clicked) {
				a_locked = !a_locked;
			}

			ImDrawList* dl = ImGui::GetWindowDrawList();
			const ImU32 col = a_locked ? kAccent : (ImGui::IsItemHovered() ? kText : kDim);
			const float bw = a_size * 0.72f;
			const float bh = a_size * 0.50f;
			const ImVec2 b0(a_pos.x + (a_size - bw) * 0.5f, a_pos.y + a_size - bh);
			const ImVec2 b1(b0.x + bw, a_pos.y + a_size);
			if (a_locked) {
				dl->AddRectFilled(b0, b1, col, 1.0f);
			} else {
				dl->AddRect(b0, b1, col, 1.0f, 0, 1.2f);
			}
			const float sr = bw * 0.30f;
			dl->AddCircle(ImVec2(a_pos.x + a_size * 0.5f, b0.y), sr, col, 12, 1.2f);
			return clicked;
		}

		void SectionHeader(const char* a_label, float a_width)
		{
			const float fs = ImGui::GetFontSize();
			ImVec2 p = ImGui::GetCursorScreenPos();
			ImDrawList* dl = ImGui::GetWindowDrawList();
			dl->AddText(p, kText, a_label);
			const float ly = p.y + fs * 1.35f;
			dl->AddLine(ImVec2(p.x, ly), ImVec2(p.x + a_width, ly), kLine, 1.0f);
			ImGui::Dummy(ImVec2(a_width, fs * 1.8f));
		}

		// Thin-line slider with end arrows and a padlock, like the ESO menu.
		bool EsoSlider(const char* a_label, float& a_value, bool& a_locked, float a_width)
		{
			ImGui::PushID(a_label);
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float fs = ImGui::GetFontSize();
			const ImVec2 start = ImGui::GetCursorScreenPos();
			const float rowH = fs * 2.6f;

			dl->AddText(start, kDim, a_label);

			const float cy = start.y + fs * 1.9f;
			const float lockSize = fs * 0.95f;
			const float arrowW = fs * 0.8f;
			const float trackL = start.x + arrowW + fs * 0.3f;
			const float trackR = start.x + a_width - lockSize - arrowW - fs * 0.9f;
			const float trackW = std::max(trackR - trackL, 1.0f);

			bool changed = false;

			// Drag area.
			ImGui::SetCursorScreenPos(ImVec2(trackL, cy - fs * 0.6f));
			ImGui::InvisibleButton("##track", ImVec2(trackW, fs * 1.2f));
			if (ImGui::IsItemActive()) {
				const float t = Clamp01((ImGui::GetIO().MousePos.x - trackL) / trackW);
				if (t != a_value) {
					a_value = t;
					changed = true;
				}
			}

			// Arrows: nudge by 5%.
			ImGui::SetCursorScreenPos(ImVec2(start.x, cy - fs * 0.6f));
			if (ImGui::InvisibleButton("##left", ImVec2(arrowW, fs * 1.2f))) {
				a_value = Clamp01(a_value - 0.05f);
				changed = true;
			}
			ImGui::SetCursorScreenPos(ImVec2(trackR + fs * 0.3f, cy - fs * 0.6f));
			if (ImGui::InvisibleButton("##right", ImVec2(arrowW, fs * 1.2f))) {
				a_value = Clamp01(a_value + 0.05f);
				changed = true;
			}

			const float ah = fs * 0.28f;
			const float lx = start.x + arrowW * 0.55f;
			dl->AddTriangleFilled(ImVec2(lx - ah, cy), ImVec2(lx + ah * 0.6f, cy - ah), ImVec2(lx + ah * 0.6f, cy + ah), kDim);
			const float rx = trackR + fs * 0.3f + arrowW * 0.45f;
			dl->AddTriangleFilled(ImVec2(rx + ah, cy), ImVec2(rx - ah * 0.6f, cy - ah), ImVec2(rx - ah * 0.6f, cy + ah), kDim);

			// Track and handle.
			dl->AddLine(ImVec2(trackL, cy), ImVec2(trackR, cy), kLine, 1.0f);
			const float hx = trackL + a_value * trackW;
			dl->AddRectFilled(ImVec2(hx - fs * 0.12f, cy - fs * 0.38f), ImVec2(hx + fs * 0.12f, cy + fs * 0.38f), kText);

			LockIcon("##lock", a_locked, ImVec2(start.x + a_width - lockSize, cy - lockSize * 0.5f), lockSize);

			ImGui::SetCursorScreenPos(start);
			ImGui::Dummy(ImVec2(a_width, rowH));
			ImGui::PopID();
			return changed;
		}

		// Muscular / Large / Thin triangle picker.
		bool TrianglePicker(BodyWeights& a_weights, bool& a_locked, float a_width, ImVec2& a_rectMin, ImVec2& a_rectMax)
		{
			ImGui::PushID("triangle");
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float fs = ImGui::GetFontSize();
			const ImVec2 start = ImGui::GetCursorScreenPos();

			const float lockSize = fs * 0.95f;
			const float triW = a_width * 0.58f;
			const float triH = triW * 0.88f;
			const float labelTop = fs * 1.5f;
			const ImVec2 pos(start.x + (a_width - triW) * 0.5f - lockSize * 0.4f, start.y + labelTop);
			const ImVec2 size(triW, triH);

			const Triangle tri;
			auto vertex = [&](Vec2 v) { return ImVec2(pos.x + v.x * size.x, pos.y + v.y * size.y); };
			const ImVec2 vM = vertex(tri.muscular);
			const ImVec2 vL = vertex(tri.large);
			const ImVec2 vT = vertex(tri.thin);

			bool changed = false;
			ImGui::SetCursorScreenPos(pos);
			ImGui::InvisibleButton("##picker", size);
			a_rectMin = pos;
			a_rectMax = ImVec2(pos.x + size.x, pos.y + size.y);
			if (ImGui::IsItemActive()) {
				const ImVec2 m = ImGui::GetIO().MousePos;
				const BodyWeights w = ToWeights(tri, { (m.x - pos.x) / size.x, (m.y - pos.y) / size.y });
				if (w.muscular != a_weights.muscular || w.large != a_weights.large || w.thin != a_weights.thin) {
					a_weights = w;
					changed = true;
				}
			}

			dl->AddTriangleFilled(vM, vL, vT, kTriFill);
			dl->AddTriangle(vM, vL, vT, kAccent, 1.5f);

			auto centered = [&](const char* text, float cx, float y) {
				const ImVec2 ts = ImGui::CalcTextSize(text);
				dl->AddText(ImVec2(cx - ts.x * 0.5f, y), kDim, text);
			};
			centered("Muscular", vM.x, vM.y - fs * 1.45f);
			const float lowY = vL.y + fs * 0.35f;
			dl->AddText(ImVec2(vL.x - fs * 0.5f, lowY), kDim, "Large");
			const ImVec2 thinSize = ImGui::CalcTextSize("Thin");
			dl->AddText(ImVec2(vT.x + fs * 0.5f - thinSize.x, lowY), kDim, "Thin");

			const Vec2 cur = ToPosition(tri, a_weights);
			const ImVec2 cp = vertex(cur);
			dl->AddCircleFilled(cp, fs * 0.38f, kText);
			dl->AddCircle(cp, fs * 0.55f, kAccent, 16, 1.2f);

			LockIcon("##lock", a_locked, ImVec2(start.x + a_width - lockSize, pos.y + triH * 0.35f), lockSize);

			ImGui::SetCursorScreenPos(start);
			ImGui::Dummy(ImVec2(a_width, labelTop + triH + fs * 2.0f));
			ImGui::PopID();
			return changed;
		}

		bool SkinPicker(int& a_skin, bool& a_locked, float a_width)
		{
			ImGui::PushID("skin");
			ImDrawList* dl = ImGui::GetWindowDrawList();
			const float fs = ImGui::GetFontSize();
			const ImVec2 start = ImGui::GetCursorScreenPos();
			const float lockSize = fs * 0.95f;

			dl->AddText(start, kDim, "Skin Color");
			const float y0 = start.y + fs * 1.4f;
			const float stripW = a_width - lockSize - fs * 0.9f;
			const float cell = stripW / kSkinColorCount;
			const float h = fs * 1.5f;

			bool changed = false;
			ImGui::SetCursorScreenPos(ImVec2(start.x, y0));
			ImGui::InvisibleButton("##strip", ImVec2(stripW, h));
			if (ImGui::IsItemActive()) {
				const int i = std::clamp(static_cast<int>((ImGui::GetIO().MousePos.x - start.x) / cell), 0, kSkinColorCount - 1);
				if (i != a_skin) {
					a_skin = i;
					changed = true;
				}
			}
			for (int i = 0; i < kSkinColorCount; ++i) {
				const ImVec2 c0(start.x + i * cell, y0);
				dl->AddRectFilled(c0, ImVec2(c0.x + cell, y0 + h), kSkinPalette[i]);
			}
			const ImVec2 s0(start.x + a_skin * cell, y0);
			dl->AddRect(ImVec2(s0.x - 1, s0.y - 1), ImVec2(s0.x + cell + 1, s0.y + h + 1), kAccent, 0.0f, 0, 2.0f);

			LockIcon("##lock", a_locked, ImVec2(start.x + a_width - lockSize, y0 + (h - lockSize) * 0.5f), lockSize);

			ImGui::SetCursorScreenPos(start);
			ImGui::Dummy(ImVec2(a_width, fs * 3.4f));
			ImGui::PopID();
			return changed;
		}

		// Plain text button: dim, brighter on hover.
		bool TextButton(const char* a_label, ImVec2 a_pos)
		{
			const ImVec2 ts = ImGui::CalcTextSize(a_label);
			ImGui::SetCursorScreenPos(a_pos);
			const bool clicked = ImGui::InvisibleButton(a_label, ImVec2(ts.x + 8.0f, ts.y + 8.0f));
			const ImU32 col = ImGui::IsItemHovered() ? kAccent : kText;
			ImGui::GetWindowDrawList()->AddText(ImVec2(a_pos.x + 4.0f, a_pos.y + 4.0f), col, a_label);
			return clicked;
		}
	}

	PanelResult DrawBodyPanel(const BodyConfig& a_config, BodyState& a_state, GearMode& a_gear, std::mt19937& a_rng)
	{
		PanelResult res;
		const ImGuiIO& io = ImGui::GetIO();
		const ImVec2 disp = io.DisplaySize;

		const float uiScale = std::clamp(disp.y / 720.0f, 1.0f, 3.0f);
		const float panelW = std::max(disp.x * 0.22f, 220.0f * uiScale);
		const float panelX = disp.x - panelW;
		const float bottomBarH = 44.0f * uiScale;

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f * uiScale, 12.0f * uiScale));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.03f, 0.03f, 0.04f, 0.82f));
		ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(kText));

		constexpr ImGuiWindowFlags kFlags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
		                                    ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
		                                    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus;

		// Main panel.
		ImGui::SetNextWindowPos(ImVec2(panelX, 0.0f));
		ImGui::SetNextWindowSize(ImVec2(panelW, disp.y - bottomBarH));
		if (ImGui::Begin("##athones_body_panel", nullptr, kFlags)) {
			ImGui::SetWindowFontScale(uiScale);
			const float w = ImGui::GetContentRegionAvail().x;
			const float fs = ImGui::GetFontSize();

			SectionHeader("Body Type", w);
			res.changed |= TrianglePicker(a_state.type, a_state.locks.type, w, res.triangleMin, res.triangleMax);
			res.changed |= EsoSlider("Height", a_state.height, a_state.locks.height, w);

			ImGui::Dummy(ImVec2(0, fs * 0.4f));
			SectionHeader("Features", w);
			res.changed |= SkinPicker(a_state.skin, a_state.locks.skin, w);
			res.changed |= EsoSlider("Body Marking", a_state.marking, a_state.locks.marking, w);

			const std::string* section = nullptr;
			for (const auto& d : a_config.sliders) {
				if (!section || *section != d.section) {
					ImGui::Dummy(ImVec2(0, fs * 0.4f));
					SectionHeader(d.section.c_str(), w);
					section = &d.section;
				}
				float& v = a_state.sliders[d.id];
				res.changed |= EsoSlider(d.label.c_str(), v, a_state.locks.sliders[d.id], w);
			}
		}
		ImGui::End();

		// Title, top-left, like the ESO screen.
		ImGui::GetForegroundDrawList()->AddText(ImGui::GetFont(), 26.0f * uiScale, ImVec2(18.0f * uiScale, 14.0f * uiScale), kText, "Body Type");

		// Bottom bar under the panel: Back / Randomize Appearance / Create.
		ImGui::SetNextWindowPos(ImVec2(panelX, disp.y - bottomBarH));
		ImGui::SetNextWindowSize(ImVec2(panelW, bottomBarH));
		if (ImGui::Begin("##athones_body_bottom", nullptr, kFlags)) {
			ImGui::SetWindowFontScale(uiScale);
			const float y = disp.y - bottomBarH + (bottomBarH - ImGui::GetFontSize()) * 0.5f - 4.0f;
			const float gap = 10.0f * uiScale;
			const float pad = 14.0f * uiScale;
			const ImVec2 bs = ImGui::CalcTextSize("Back");
			const ImVec2 rs = ImGui::CalcTextSize("Randomize Appearance");
			const ImVec2 cs = ImGui::CalcTextSize("Create");
			const float backX = panelX + pad;
			const float createX = panelX + panelW - pad - cs.x - 8.0f;
			// Centered, but never overlapping its neighbours on narrow panels.
			float randX = panelX + (panelW - rs.x) * 0.5f;
			randX = std::clamp(randX, backX + bs.x + 8.0f + gap, std::max(createX - rs.x - 8.0f - gap, backX + bs.x + 8.0f + gap));

			if (TextButton("Back", ImVec2(backX, y))) {
				res.back = true;
			}
			if (TextButton("Randomize Appearance", ImVec2(randX, y))) {
				RandomizeUnlocked(a_config, a_state, a_rng);
				res.randomized = true;
				res.changed = true;
			}
			if (TextButton("Create", ImVec2(createX, y))) {
				res.create = true;
			}
		}
		ImGui::End();

		// Gear preview radios, bottom-left.
		ImGui::SetNextWindowPos(ImVec2(12.0f * uiScale, disp.y - 70.0f * uiScale));
		ImGui::SetNextWindowSize(ImVec2(170.0f * uiScale, 60.0f * uiScale));
		ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.05f, 0.06f, 0.07f, 0.8f));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.12f, 0.16f, 0.18f, 0.9f));
		ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.12f, 0.16f, 0.18f, 0.9f));
		ImGui::PushStyleColor(ImGuiCol_CheckMark, ImGui::ColorConvertU32ToFloat4(kAccent));
		if (ImGui::Begin("##athones_body_gear", nullptr, kFlags)) {
			ImGui::SetWindowFontScale(uiScale);
			int g = static_cast<int>(a_gear);
			if (ImGui::RadioButton("No Gear", &g, static_cast<int>(GearMode::None))) {
				a_gear = GearMode::None;
				res.changed = true;
			}
			if (ImGui::RadioButton("Current Gear", &g, static_cast<int>(GearMode::Current))) {
				a_gear = GearMode::Current;
				res.changed = true;
			}
		}
		ImGui::End();
		ImGui::PopStyleColor(5);

		ImGui::PopStyleColor(2);
		ImGui::PopStyleVar(2);
		return res;
	}
}
