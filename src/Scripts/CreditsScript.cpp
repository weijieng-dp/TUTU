/*!
@file       CreditsScript.cpp
@date       19/12/2026
@brief      Implements CreditsScript click-anywhere fade back to MainMenu.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#include "CreditsScript.h"
#include "FadeScript.h"
#include "../CoreLib/ResourceManager.h"

void CreditsScript::OnStart(Registry&)
{
	hasTriggeredExit = false;
}

void CreditsScript::OnUpdate(Registry&, float dt, bool)
{
	if (scrollParent.IsValid())
	{
		if (UITransformComponent* ui = scrollParent.GetComponent<UITransformComponent>())
		{
			ui->relativePos.y += scrollSpeed * dt;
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
