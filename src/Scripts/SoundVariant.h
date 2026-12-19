/*!
@file       SoundVariant.h
@date       19/12/2026
@brief      Declares the SoundVariant utility for selecting non-repeating
            numbered audio clip variants with a per-key duplicate-play cooldown.

Copyright (C) 2026 DigiPen Institute of Technology. All rights reserved.

*//*______________________________________________________________________*/
#pragma once
#include <chrono>
#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

/*!
* \brief
*    Selects numbered sound variants (for example, the N in "OniAttackN.wav")
*    without repeating the previous variant for the same key. State is shared
*    across all callers using the same key.
*/
class SoundVariant {
public:
	using Clock = std::chrono::steady_clock;

	/*!
	* \brief
	*    Minimum interval between plays of the same key so simultaneous triggers
	*    do not stack and phase against each other.
	*/
	static constexpr std::chrono::milliseconds cooldown{ 40 };

	/*!
	* \brief
	*    Returns the next variant index in [1, count] that differs from the
	*    previous variant returned for this key, or std::nullopt if the key
	*    is still within its cooldown window.
	*
	* \param[in] key   - Identifier shared by callers of the same sound event.
	* \param[in] count - Total number of variants available for this key.
	* \param[in] now   - Current timestamp used for cooldown evaluation.
	*
	* \return
	*    Selected 1-based variant index, or std::nullopt when suppressed.
	*/
	static std::optional<int> TryNext(const std::string& key, int count, Clock::time_point now = Clock::now());

private:
	/*!
	* \brief
	*    Per-key shuffle bag and last-play timestamp state.
	*/
	struct Bag {
		std::vector<int> order;
		std::size_t pos = 0;
		std::optional<Clock::time_point> lastPlayed;
	};

	/*!
	* \brief
	*    Draws the next variant from the given bag, reshuffling when exhausted
	*    without repeating the last drawn value across cycle boundaries.
	*
	* \param[in,out] bag   - Key state bag to draw from.
	* \param[in]     count - Total number of variants in the bag.
	*
	* \return
	*    Selected 1-based variant index.
	*/
	static int Draw(Bag& bag, int count);

	static std::unordered_map<std::string, Bag> bags;
	static std::mt19937 gen;
};
