#include "EnemyStatusEffectScript.h"
#include "GameobjectPoolScript.h"
void EnemyStatusEffectScript::OnStart(Registry & r)
{
	enemyComp = this->GetComponent<EnemyComponent>(r);
	hp = this->GetComponent<HealthScript>(r);
	physics = this->GetComponent<PhysicsComponent>(r);

	if (enemyComp) {
		initialMS = static_cast<double>(enemyComp->velocity);
	}
	vfxScript = this->GetComponent<FlashingVFX>(r);
	if (vfxScript) {
		originalColor = vfxScript->colorToBlink;
		originalFlashDuration = vfxScript->blinkTotalTime;
	}

	auto goopVec = r.GetEntitiesWithComponent<GameobjectPoolScript>();
	if (goopVec.empty()) {
		// Create one if it does not exist yet
		GameObject go = CreateGameobject();
		go.AddComponent<GameobjectPoolScript>();
		goopVec.push_back(go.GetEntityID());
	}

	objPool = goopVec[0];
	objPool.GetComponent<GameobjectPoolScript>()->AddPrefab(freezeParticle.GetPrefabName());

	// Looping emitters that stay on the enemy while each status is active
	poisonParticle = SpawnStatusEmitter(r, poisonParticle, poisonColor);
	slowParticle = SpawnStatusEmitter(r, slowParticle, slowColor);
	freezeAuraParticle = SpawnStatusEmitter(r, freezeAuraParticle, freezeColor);
};

GameObject EnemyStatusEffectScript::SpawnStatusEmitter(Registry& r, GameObject prefab, Color const& color)
{
	GameObject emitter = prefab.Instantiate();
	if (!emitter.GetEntityID())
		return emitter;
	emitter.SetParent(entity);

	if (ParticleEmitterComponent* pe = emitter.GetComponent<ParticleEmitterComponent>()) {
		// Set emitter radius to half the enemy width
		pe->radius = r.GetComponent<TransformComponent>(entity)->scale.x * 0.5f;
		// Match the flash color, keeping the prefab's alpha fade
		pe->startColor = Color{ color.r, color.g, color.b, pe->startColor.a };
		pe->endColor = Color{ color.r, color.g, color.b, pe->endColor.a };
		pe->enabled = false;
	}
	return emitter;
}

void EnemyStatusEffectScript::SetEmitterEnabled(GameObject& emitter, bool enabled)
{
	if (!emitter.GetEntityID())
		return;
	if (ParticleEmitterComponent* pe = emitter.GetComponent<ParticleEmitterComponent>())
		pe->enabled = enabled;
}

void EnemyStatusEffectScript::UpdateStatusVisuals(bool poisonApplied, bool slowApplied, bool freezeApplied)
{
	bool const poisonActive = poison.duration > 0.f;
	bool const slowActive = slow.duration > 0.f;
	bool const freezeActive = freeze.duration > 0.f;

	// Every active status shows its own particles
	SetEmitterEnabled(poisonParticle, poisonActive);
	SetEmitterEnabled(slowParticle, slowActive);
	SetEmitterEnabled(freezeAuraParticle, freezeActive);

	if (!vfxScript)
		return;

	// The flash shows only the highest priority status
	ShownStatus next{ ShownStatus::None };
	StatusEffect const* effect{ nullptr };
	Color color{ originalColor };
	bool applied{ false };
	if (freezeActive) {
		next = ShownStatus::Freeze; effect = &freeze; color = freezeColor; applied = freezeApplied;
	}
	else if (poisonActive) {
		next = ShownStatus::Poison; effect = &poison; color = poisonColor; applied = poisonApplied;
	}
	else if (slowActive) {
		next = ShownStatus::Slow; effect = &slow; color = slowColor; applied = slowApplied;
	}

	if (next == shownStatus && !applied)
		return;
	shownStatus = next;

	if (!effect) {
		vfxScript->colorToBlink = originalColor;
		vfxScript->blinkTotalTime = originalFlashDuration;
		return;
	}

	vfxScript->colorToBlink = color;
	vfxScript->blinkTotalTime = std::max(effect->duration - effect->timeElapsed, 0.f);
	vfxScript->StartFlashing();
}

void EnemyStatusEffectScript::OnUpdate(Registry &r, float dt, bool)
{
	if (!enemyComp)
		return;

	// A fresh or re-applied status has not ticked yet this frame
	bool const poisonApplied = poison.duration > 0.f && poison.timeElapsed == 0;
	bool const slowApplied = slow.duration > 0.f && slow.timeElapsed == 0;
	bool const freezeApplied = freeze.duration > 0.f && freeze.timeElapsed == 0;

	if (poison.duration) {
		if (poison.timeElapsed > poison.duration) {
			poison = PoisonEffect{ 0,0 };
		}
		else if (hp) {
			hp->currHealth = static_cast<int>(poison.UpdateCallback(dt, static_cast<double>(hp->currHealth)));
		}
	}
	if (slow.duration) {
		if (slow.timeElapsed > slow.duration) {
			slow = SlowEffect{ 0,0 };
			enemyComp->velocity = static_cast<float>(initialMS);
		}
		else {
			enemyComp->velocity = static_cast<float>(slow.UpdateCallback(dt, initialMS));
		}
	}
	if (freeze.duration) {
		if (freeze.timeElapsed > freeze.duration) {
			freeze = FreezeEffect{ 0.f,0.f };
			enemyComp->velocity = static_cast<float>(initialMS);
		}
		else if (hp) {
			int newHp = static_cast<int>(freeze.UpdateCallback(dt, static_cast<double>(hp->currHealth)));
			if(hp->currHealth != newHp) {
				hp->currHealth = newHp;
				GameObject particle = objPool.GetComponent<GameobjectPoolScript>()->GetGameobject(freezeParticle.GetPrefabName());
				particle.SetActive(true);
				particle.GetComponent<TransformComponent>()->translate = r.GetComponent<TransformComponent>(entity)->translate;
				particle.GetComponent<ParticleEmitterComponent>()->enabled = true;
			}
		}
	}
	if (knockback.duration) {
		if (physics) {
			if (knockback.UpdateCallback(dt, 0)) {
				physics->netForce.x = knockback.direction.x * knockback.effectiveness;
				physics->netForce.y = knockback.direction.y * knockback.effectiveness;
			}
			else {
				physics->netForce.x = 0;
				physics->netForce.y = 0;
				physics->velocity.x = 0;
				physics->velocity.y = 0;
				knockback.duration = 0;
			};
		}
	}

	UpdateStatusVisuals(poisonApplied, slowApplied, freezeApplied);
};

void EnemyStatusEffectScript::OnFixedUpdate(Registry&, float, bool)
{
};
