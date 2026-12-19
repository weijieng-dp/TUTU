/*!
@file       CreditsScript.h
@date       19/12/2026
@brief      Declares CreditsScript, which listens for any click/tap or cancel
            input in the Credits scene and fades back to MainMenu via FadeScript.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#pragma once
#include "../CoreLib/Components.h"
#include "../CoreLib/ScriptingAPI.h"
#include "../CoreLib/GameObjects.h"

/*!
* \brief
*    Handles returning from the Credits scene to MainMenu with a fade transition
*    whenever the player clicks anywhere on the screen.
*/
class CreditsScript : public ScriptInstance
{
public:
	void BindFrom() {
		GetComponent<CreditsScript>(*CEO::Get<Registry>())->entity = entity;
		*this = *GetComponent<CreditsScript>(*CEO::Get<Registry>());
	};
	void BindTo() { *GetComponent<CreditsScript>(*CEO::Get<Registry>()) = *this; };

	/*!
	* \brief
	*    Fade overlay GameObject with a FadeScript component targeting MainMenu.
	*/
	GameObject fadeGameObject;

	/*!
	* \brief
	*    Parent UI GameObject containing all scrolling credits text and image
	*    children. Its UITransformComponent relativePos.y moves upward each frame.
	*/
	GameObject scrollParent;

	/*!
	* \brief
	*    Upward scroll speed in UI pixel units per second.
	*/
	float scrollSpeed = 80.0f;

	/*!
	* \brief
	*    Target scrollParent relativePos.y at which the credits automatically fade
	*    back to MainMenu. When <= 0, the end position is computed automatically
	*    from the lowest child under scrollParent so it fades out right after the
	*    last line clears the top of the screen.
	*/
	float endScrollY = 0.0f;

	/*!
	* \brief
	*    Resets runtime exit state when the Credits scene starts.
	* \param[in] registry - The ECS registry.
	*/
	void OnStart(Registry& registry);

	/*!
	* \brief
	*    Triggers FadeToBlack back to MainMenu on any click/tap after fade-in finishes.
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
	float computedEndScrollY = 0.0f;  /*!< Auto-calculated or overridden end Y position. */
	bool hasEndScrollY = false;       /*!< True when an auto-fade end Y is available. */
	bool hasTriggeredExit = false;    /*!< Prevents triggering FadeToBlack more than once. */
};

REFL_AUTO(
	type(CreditsScript),
	field(fadeGameObject),
	field(scrollParent),
	field(scrollSpeed),
	field(endScrollY)
)
