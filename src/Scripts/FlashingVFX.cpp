/*!
@file       FlashingVFX.cpp
@author     Kaeden Tan (kaedenjiawei.tan)
@date       20/01/2026

Implementation of the FlashingVFX script.

Implements a script-driven visual effect that applies a timed
flashing color animation to a SpriteRendererComponent. The effect
supports configurable duration, interval, peak hold, delay, and
can be triggered via events or script callbacks.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.
*//*______________________________________________________________________*/

#include "FlashingVFX.h"
#include "../CoreLib/EventsDispatcher.h"
#include "../CoreLib/CEO.h"	

void FlashingVFX::OnStart(Registry& r)
{
	CollectSprites(r);
	if (sprites.empty()) {
		LOGE("FlashingVFX found no SpriteRendererComponent to flash");
	}
};

void FlashingVFX::CollectSprites(Registry& r)
{
	sprites.clear();
	auto addSprite = [&](EntityRegistry::Entity e) {
		SpriteRendererComponent* sprite = r.GetComponent<SpriteRendererComponent>(e);
		if (!sprite)
			return;
		for (FlashSprite const& fs : sprites)
			if (fs.sprite == sprite)
				return;
		sprites.push_back(FlashSprite{ sprite, sprite->color });
	};

	if (target.GetEntityID())
		addSprite(target.GetEntityID());
	if (additionalTarget.GetEntityID())
		addSprite(additionalTarget.GetEntityID());

	if (autoCollectAnimated) {
		if (r.GetComponent<AnimatorComponent>(entity))
			addSprite(entity);
		GameObject self{ entity };
		for (GameObject& child : self.GetChildrenWithComponent<AnimatorComponent>())
			addSprite(child.GetEntityID());
	}

	// Fall back to this entity's own sprite when nothing else was found
	if (sprites.empty())
		addSprite(entity);
}

void FlashingVFX::OnUpdate(Registry&, float, bool)
{
	// No per-frame update logic required
};

void FlashingVFX::OnFixedUpdate(Registry&, float dt, bool)
{
	if (!sprites.empty()) {
		// Decrease remaining blink time if active
		blinkTimeLeft = blinkTimeLeft > 0.f ? blinkTimeLeft - dt : blinkTimeLeft;

		// If blinking is active
		if (blinkTimeLeft > 0.f && blinkTimeLeft <= blinkTotalTime) {

			// Accumulate blink interval time
			blinkDt += dt;

			// Clamp blink time within a single interval
			blinkDt = std::clamp(blinkDt, 0.f, blinkInterval);

			float lerpValue = 1.f;

			// Ramp up towards flash color
			if (blinkDt < blinkPeak) {
				lerpValue = blinkDt / blinkPeak;
			}
			// Ramp back down to original color
			else if (blinkDt > blinkInterval - blinkPeak) {
				lerpValue =
					(blinkPeak - (blinkDt - blinkInterval / 2)) / blinkPeak;
			}
			
			for (FlashSprite& fs : sprites)
			{
				Color const& from = fs.originalColor;
				// Lerp each color channel independently
				fs.sprite->color.r = from.r + (colorToBlink.r - from.r) * lerpValue;
				fs.sprite->color.g = from.g + (colorToBlink.g - from.g) * lerpValue;
				fs.sprite->color.b = from.b + (colorToBlink.b - from.b) * lerpValue;
				fs.sprite->color.a = from.a + (colorToBlink.a - from.a) * lerpValue;
			}


			// Reset interval timer once a full blink cycle completes
			if (blinkDt == blinkInterval)
				blinkDt = 0.f;
		}
		// Reset color once blinking finishes
		else if (blinkTimeLeft <= 0.f && triggered) {
			for (FlashSprite& fs : sprites)
				fs.sprite->color = fs.originalColor;
			triggered = false;
		}
	}
};

void FlashingVFX::StartFlashing()
{
	// Children may be created after OnStart, so try again if nothing was found
	if (sprites.empty())
		CollectSprites(*CEO::Get<Registry>());

	if (!sprites.empty()) {
		for (FlashSprite& fs : sprites) {
			// Store original color if starting fresh
			if (blinkTimeLeft <= 0)
				fs.originalColor = fs.sprite->color;
			// Restore original color if retriggered mid-flash
			else
				fs.sprite->color = fs.originalColor;
		}

		// Reset blink timers
		blinkTimeLeft = blinkTotalTime + delay;
		blinkDt = 0;

		// Calculate peak time for rising/falling color interpolation
		blinkPeak =
			std::clamp(
				(blinkInterval - blinkPeakHold) / 2.f,
				0.f,
				blinkInterval);

		// Mark flashing as active
		triggered = true;
	}
	else {
		// Safety log if sprite component is missing
		LOGE("FlashingVFX found no SpriteRendererComponent to flash");
	}
}
