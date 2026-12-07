#ifndef STREAMING_CONDITIONS_H
#define STREAMING_CONDITIONS_H

#include "../player.h"
#include "../utility.h"

#include <bitset>
#include <cstddef>
#include <limits>
#include <unordered_set>

namespace Streaming
{
	template<std::size_t N, typename T>
	inline bool doesPlayerSatisfyConditions(const std::bitset<N> &a, const T &b, const std::unordered_set<T> &c, const T &d, const std::unordered_set<T> &e, const T &f)
	{
		return (a[b] && (c.empty() || c.find(d) != c.end()) && (e.empty() || e.find(f) != e.end()));
	}

	template<std::size_t N, typename T>
	inline bool doesPlayerSatisfyConditions(const std::bitset<N> &a, const T &b, const std::unordered_set<T> &c, const T &d, const std::unordered_set<T> &e, const T &f, const std::unordered_set<T> &g, const std::unordered_set<T> &h, bool i)
	{
		return (a[b] && (c.empty() || c.find(d) != c.end()) && (e.empty() || e.find(f) != e.end()) && (g.empty() || i ? !Utility::isContainerWithinContainer(g, h) : Utility::isContainerWithinContainer(g, h)));
	}

	template<typename Traits>
	inline bool isItemInStreamRange(const Player &player, const typename Traits::ItemType &item, float radiusMultiplier, float &distance)
	{
		if (item.comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
		{
			distance = std::numeric_limits<float>::infinity() * -1.0f;
		}
		else
		{
			distance = Traits::distance(player.position, item);
		}
		if (!(distance < (item.comparableStreamDistance * radiusMultiplier)))
		{
			return false;
		}
		return doesPlayerSatisfyConditions(item.players, player.playerId, item.interiors, player.interiorId, Traits::worlds(item), player.worldId, item.areas, player.internalAreas, item.inverseAreaChecking);
	}
}

#endif
