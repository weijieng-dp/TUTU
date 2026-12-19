/*!
@file       SplashScreenScript.h
@date       19/12/2026
@brief      Declares SplashScreenScript, which waits for the scene's FadeScript
            to finish fading in, holds the splash logo for a configurable duration
            (with optional skip input), and triggers FadeToBlack to advance to
            the next scene.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#pragma once
#include "../CoreLib/Components.h"
#include "../CoreLib/ScriptingAPI.h"
#include "../CoreLib/GameObjects.h"

/*!
* \brief
*    Controls timed fade-in, hold, and fade-out transitions for splash screens.
*/
class SplashScreenScript : public ScriptInstance
{
public:
	void BindFrom() {
		GetComponent<SplashScreenScript>(*CEO::Get<Registry>())->entity = entity;
		*this = *GetComponent<SplashScreenScript>(*CEO::Get<Registry>());
	};
	void BindTo() { *GetComponent<SplashScreenScript>(*CEO::Get<Registry>()) = *this; };

	/*!
	* \brief
	*    Fade overlay GameObject with a FadeScript component whose sceneToTransition
	*    points to the next splash screen or start screen.
	*/
	GameObject fadeGameObject;

	/*!
	* \brief
	*    Time in seconds to display the logo after the initial fade-in completes.
	*/
	float holdDuration = 1.0f;

	/*!
	* \brief
	*    When true, player click/tap or key/gamepad press skips the remaining hold
	*    time and begins fading out immediately.
	*/
	bool allowSkip = false;

	/*!
	* \brief
	*    Resets runtime hold timer and transition flags when the splash scene starts.
	* \param[in] registry - The ECS registry.
	*/
	void OnStart(Registry& registry);

	/*!
	* \brief
	*    Counts down the hold timer after fade-in completes and triggers FadeToBlack.
	* \param[in] registry   - The ECS registry.
	* \param[in] dt         - Delta time in seconds.
	* \param[in] firstframe - Whether this is the first frame of the update.
	*/
	void OnUpdate(Registry& registry, float dt, bool firstframe);

	/*!
	* \brief
	*    Fixed-timestep update callback (unused).
	* \param[in] registry   - The ECS registry.
	* \param[in] dt         - Fixed delta time in seconds.
	* \param[in] firstframe - Whether this is the first frame of the fixed update.
	*/
	void OnFixedUpdate(Registry& registry, float dt, bool firstframe);

	REFLECTABLE_PROPERTIES;

private:
	float holdTimer = 0.0f;           /*!< Elapsed hold time since fade-in finished. */
	bool hasTriggeredFadeOut = false; /*!< Prevents triggering FadeToBlack more than once. */
};

REFL_AUTO(
	type(SplashScreenScript),
	field(fadeGameObject),
	field(holdDuration),
	field(allowSkip)
)
