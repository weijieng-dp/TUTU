/*!
@file       SoundVariant.cpp
@date       19/12/2026
@brief      Implements the SoundVariant shuffle-bag and cooldown selector.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#include "SoundVariant.h"
#include <algorithm>
#include <numeric>
#include <utility>

std::unordered_map<std::string, SoundVariant::Bag>	SoundVariant::bags;
std::mt19937										SoundVariant::gen{ std::random_device{}() };

std::optional<int> SoundVariant::TryNext(const std::string& key, int count, Clock::time_point now)
{
	if (count < 1) return std::nullopt;

	Bag& bag = bags[key];
	if (bag.lastPlayed && now - *bag.lastPlayed < cooldown) return std::nullopt;

	bag.lastPlayed = now;
	return Draw(bag, count);
}

int SoundVariant::Draw(Bag& bag, int count)
{
	if (bag.order.empty())
	{
		bag.order.resize(count);
		std::iota(bag.order.begin(), bag.order.end(), 1);
		std::shuffle(bag.order.begin(), bag.order.end(), gen);
	}
	// Two variants keep their order, so they strictly alternate.
	else if (bag.pos == bag.order.size())
	{
		bag.pos = 0;
		if (count > 2)
		{
			const int last = bag.order.back();
			std::shuffle(bag.order.begin(), bag.order.end(), gen);
			if (bag.order.front() == last) std::swap(bag.order[0], bag.order[1]);
		}
	}

	return bag.order[bag.pos++];
}
