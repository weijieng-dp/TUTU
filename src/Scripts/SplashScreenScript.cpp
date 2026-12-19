/*!
@file       SplashScreenScript.cpp
@date       19/12/2026
@brief      Implements SplashScreenScript timed hold and skip handling.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#include "SplashScreenScript.h"
#include "FadeScript.h"

void SplashScreenScript::OnStart(Registry&)
{
	holdTimer = 0.0f;
	hasTriggeredFadeOut = false;
}

void SplashScreenScript::OnUpdate(Registry&, float dt, bool)
{
	if (hasTriggeredFadeOut || !fadeGameObject.IsValid())
		return;

	FadeScript* fadeScript = fadeGameObject.GetComponent<FadeScript>();
	if (!fadeScript)
		return;

	// Wait until the initial fade-in from black finishes before counting hold time.
	if (!fadeScript->fadeToBlack || fadeScript->fade)
		return;

	holdTimer += dt;

	bool skipPressed = false;
	if (allowSkip)
	{
#ifdef PLATFORM_WINDOWS
		skipPressed = Input::IsButtonPressed(GLFW_MOUSE_BUTTON_LEFT)
			|| Input::IsKeyPressed(GLFW_KEY_SPACE)
			|| Input::IsKeyPressed(GLFW_KEY_ENTER)
			|| Input::IsKeyPressed(GLFW_KEY_ESCAPE)
			|| Input::IsGamepadButtonPressed(Input::GamepadButton::A, 0);
#else
		skipPressed = Input::IsPointerPressed(0);
#endif
	}

	if (holdTimer >= holdDuration || skipPressed)
	{
		hasTriggeredFadeOut = true;
		fadeScript->FadeToBlack();
	}
}

void SplashScreenScript::OnFixedUpdate(Registry&, float, bool)
{
}
