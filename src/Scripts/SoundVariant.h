#pragma once
#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

// Picks which numbered variant of a sound to play, e.g. the N in "OniAttackN.wav".
// State is shared by every caller that uses the same key.
class SoundVariant {
public:
	using Clock = std::chrono::steady_clock;

	// Plays of one key closer together than this are dropped, so copies do not stack.
	static constexpr std::chrono::milliseconds cooldown{ 40 };

	// Returns a variant in 1..count that differs from the key's previous one,
	// or nothing if the key is still on cooldown. A key must always use the same count.
	static std::optional<int> TryNext(const std::string& key, int count, Clock::time_point now = Clock::now());

private:
	struct Bag {
		std::vector<int> order;
		std::size_t pos = 0;
		std::optional<Clock::time_point> lastPlayed;
	};

	static int Draw(Bag& bag, int count);

	static std::unordered_map<std::string, Bag> bags;
	static std::mt19937 gen;
};
