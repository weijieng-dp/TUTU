/*!
@file       CreditsScript.cpp
@date       19/12/2026
@brief      Implements CreditsScript click-anywhere fade back to MainMenu.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#include "CreditsScript.h"
#include "FadeScript.h"
#include "../CoreLib/ResourceManager.h"
#include <algorithm>
#include <limits>

void CreditsScript::OnStart(Registry& registry)
{
	hasTriggeredExit = false;
	hasEndScrollY = false;
	computedEndScrollY = 0.0f;

	if (endScrollY > 0.0f)
	{
		computedEndScrollY = endScrollY;
		hasEndScrollY = true;
		return;
	}

	if (!scrollParent.IsValid())
		return;

	// Compute the lowest local Y among children of scrollParent so the scene
	// fades back to MainMenu automatically once the last item clears the top.
	constexpr float kViewportHalfHeight = 540.0f;
	constexpr float kClearMargin = 60.0f;
	float lowestLocalY = std::numeric_limits<float>::max();
	bool foundChild = false;

	auto* parentHier = scrollParent.GetComponent<HierarchyComponnent>();
	Registry::Entity child = parentHier ? parentHier->firstChild : 0;
	while (child != 0)
	{
		if (auto* ui = registry.GetComponent<UITransformComponent>(child))
		{
			float childBottomY = ui->relativePos.y;
			if (auto* text = registry.GetComponent<TextRendererComponent>(child))
			{
				size_t lineCount = 1 + static_cast<size_t>(std::count(text->text.begin(), text->text.end(), '\n'));
				float fontRes = (text->font && text->font->resolution > 0.f) ? text->font->resolution : static_cast<float>(text->fontSize);
				float lineStep = fontRes * 0.5f + text->linePadding;
				childBottomY -= static_cast<float>(lineCount) * lineStep;
			}
			else
			{
				childBottomY -= ui->size.y * 0.5f;
			}
			lowestLocalY = std::min(lowestLocalY, childBottomY);
			foundChild = true;
		}
		auto* childHier = registry.GetComponent<HierarchyComponnent>(child);
		child = childHier ? childHier->nextSibling : 0;
	}

	if (foundChild)
	{
		computedEndScrollY = -lowestLocalY + kViewportHalfHeight + kClearMargin;
		hasEndScrollY = true;
	}
}

void CreditsScript::OnUpdate(Registry&, float dt, bool)
{
	bool reachedEnd = false;
	if (scrollParent.IsValid())
	{
		if (UITransformComponent* ui = scrollParent.GetComponent<UITransformComponent>())
		{
			ui->relativePos.y += scrollSpeed * dt;
			if (hasEndScrollY && ui->relativePos.y >= computedEndScrollY)
			{
				reachedEnd = true;
			}
		}
	}

	if (hasTriggeredExit || !fadeGameObject.IsValid())
		return;

	FadeScript* fadeScript = fadeGameObject.GetComponent<FadeScript>();
	if (!fadeScript)
		return;

	// Wait until the initial fade-in completes so the MainMenu click cannot exit immediately.
	if (!fadeScript->fadeToBlack || fadeScript->fade)
		return;

	if (reachedEnd)
	{
		hasTriggeredExit = true;
		fadeScript->FadeToBlack();
		return;
	}

	bool exitPressed = false;
#ifdef PLATFORM_WINDOWS
	exitPressed = Input::IsButtonPressed(GLFW_MOUSE_BUTTON_LEFT)
		|| Input::IsKeyPressed(GLFW_KEY_ESCAPE)
		|| Input::IsGamepadButtonPressed(Input::GamepadButton::A, 0)
		|| Input::IsGamepadButtonPressed(Input::GamepadButton::B, 0);
#else
	exitPressed = Input::IsPointerPressed(0);
#endif

	if (exitPressed)
	{
		hasTriggeredExit = true;
		CEO::Instance().GetManager<ResourceManager>()->GetAudio("SFX\\UI\\UIButtonPressed.wav", "SFX").Play();
		fadeScript->FadeToBlack();
	}
}

void CreditsScript::OnFixedUpdate(Registry&, float, bool)
{
}
