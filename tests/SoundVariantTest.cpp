#include "SoundVariant.h"
#include <iostream>
#include <set>
#include <string>

namespace {
	int failures = 0;

	void Check(bool ok, const std::string& what)
	{
		if (ok) return;
		++failures;
		std::cerr << "FAILED: " << what << '\n';
	}

	void TestNoRepeatsAndFullCycles(int count)
	{
		const std::string key = "Cycle" + std::to_string(count);
		SoundVariant::Clock::time_point now{};
		int last = 0;

		for (int cycle = 0; cycle < 1000; ++cycle)
		{
			std::set<int> seen;
			for (int i = 0; i < count; ++i)
			{
				const int variant = SoundVariant::TryNext(key, count, now).value_or(0);
				now += SoundVariant::cooldown;
				Check(variant >= 1 && variant <= count, key + " stays in range");
				Check(count == 1 || variant != last, key + " never repeats back to back");
				seen.insert(variant);
				last = variant;
			}
			Check(static_cast<int>(seen.size()) == count, key + " plays every variant each cycle");
		}
	}

	void TestCooldown()
	{
		using std::chrono::milliseconds;
		const SoundVariant::Clock::time_point start{};

		const auto first = SoundVariant::TryNext("Cooldown", 2, start);
		Check(first.has_value(), "first play is allowed");
		Check(!SoundVariant::TryNext("Cooldown", 2, start), "same-frame play is dropped");
		Check(!SoundVariant::TryNext("Cooldown", 2, start + milliseconds(39)), "39 ms play is dropped");
		Check(SoundVariant::TryNext("CooldownOther", 2, start).has_value(), "keys cool down independently");

		const auto second = SoundVariant::TryNext("Cooldown", 2, start + milliseconds(40));
		Check(second.has_value(), "dropped plays do not extend the cooldown");
		Check(second != first, "dropped plays do not use up a variant");
	}

	void TestKeysAreIndependent()
	{
		SoundVariant::Clock::time_point now{};
		int lastA = 0;
		int lastB = 0;
		for (int i = 0; i < 1000; ++i)
		{
			const int a = SoundVariant::TryNext("KeyA", 2, now).value_or(0);
			Check(a != 0 && a != lastA, "KeyA alternates while other keys play");
			lastA = a;
			if (i % 3 == 0)
			{
				const int b = SoundVariant::TryNext("KeyB", 2, now).value_or(0);
				Check(b != 0 && b != lastB, "KeyB alternates while other keys play");
				lastB = b;
			}
			now += SoundVariant::cooldown;
		}
	}
}

int main()
{
	for (int count : { 1, 2, 3, 7, 8 }) TestNoRepeatsAndFullCycles(count);
	TestCooldown();
	TestKeysAreIndependent();
	Check(!SoundVariant::TryNext("Empty", 0), "a key with no variants plays nothing");

	if (failures == 0) std::cout << "All SoundVariant tests passed\n";
	return failures == 0 ? 0 : 1;
}
