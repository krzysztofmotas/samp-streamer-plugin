/*
 * Copyright (C) 2017 Incognito
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef UTILITY_MISC_H
#define UTILITY_MISC_H

#include "../item.h"

namespace Utility
{
	std::unordered_map<int, Item::SharedActor>::iterator destroyActor(std::unordered_map<int, Item::SharedActor>::iterator a);
	std::unordered_map<int, Item::SharedArea>::iterator destroyArea(std::unordered_map<int, Item::SharedArea>::iterator a);
	std::unordered_map<int, Item::SharedCheckpoint>::iterator destroyCheckpoint(std::unordered_map<int, Item::SharedCheckpoint>::iterator c);
	std::unordered_map<int, Item::SharedMapIcon>::iterator destroyMapIcon(std::unordered_map<int, Item::SharedMapIcon>::iterator m);
	std::unordered_map<int, Item::SharedObject>::iterator destroyObject(std::unordered_map<int, Item::SharedObject>::iterator o);
	std::unordered_map<int, Item::SharedPickup>::iterator destroyPickup(std::unordered_map<int, Item::SharedPickup>::iterator p);
	void recreatePlayerPickups(const Item::SharedPickup &pickup);
	int createInternalActor(const Item::Actor &actor, int worldId);
	int findPlayerInternalActor(int actorId, const Player &player);
	bool isPlanarArea(int type);
	Eigen::Vector3f getAreaCentre(const Item::Area &area, const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position);
	void setObjectPosition(const Item::SharedObject &object, const Eigen::Vector3f &position);
	bool hasMoveRotation(const Item::Object::Move &move);
	void restartObjectMoveRotation(Item::Object &object);
	void restartObjectMove(Item::Object &object);
	void extendAttachedObjectStreamDistance(Item::Object &object);
	void restoreObjectStreamDistance(Item::Object &object);
	void sendObjectPosition(const Item::Object &object);
	void sendTextLabelText(const Item::SharedTextLabel &textLabel);
	void sendObjectRotation(const Item::Object &object);
	void sendInternalActorsPosition(const Item::Actor &actor);
	void sendInternalActorsHealth(const Item::Actor &actor);
	void recreateInternalActors(const Item::Actor &actor);
	void setActorPosition(const Item::SharedActor &actor, const Eigen::Vector3f &position, bool recreate);
	std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator destroyRaceCheckpoint(std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r);
	std::unordered_map<int, Item::SharedTextLabel>::iterator destroyTextLabel(std::unordered_map<int, Item::SharedTextLabel>::iterator t);

	const std::string &getTextLabelTextForLanguage(const Item::SharedTextLabel &textLabel, int language);
	const std::string &getMaterialTextForLanguage(const std::shared_ptr<Item::Object::Material::Text> &materialText, int language);
	void sendPlayerMaterialText(int playerId, int internalId, int index, const Item::Object::Material::Text &text, const std::string &value);
	void sendObjectMaterialText(const Item::Object &object, int index);
	void sendObjectMaterialLanguageText(const Item::Object &object, int index, int language);
	void sendTextLabelLanguageText(const Item::SharedTextLabel &textLabel, int language);
	void forEachPlayerWithLanguage(std::unordered_map<int, int> Player::*internalItems, int itemId, int language, const std::function<void(Player &player, int internalId)> &callback);

	// Every read of a player's streaming position from open.mp goes through here. Returns false and keeps
	// the previous position when the client reports the SA-MP spectator fallback camera position.
	bool readPlayerStreamPosition(Player &player);

	std::size_t getChunkTickRate(int type, int playerid);
	bool setChunkTickRate(int type, std::size_t value, int playerid);

	std::size_t getMaxVisibleItems(int type, int playerid);
	bool setMaxVisibleItems(int type, std::size_t value, int playerid);

	float getRadiusMultiplier(int type, int playerid);
	bool setRadiusMultiplier(int type, float value, int playerid);

	void processPendingDestroyedActors();
	void setTextLabelAttachment(const Item::SharedTextLabel &textLabel, int player, int vehicle);
	void updateAreaSize(Item::Area &area);

	inline void setAreaRadius(Item::Area &area, float radius)
	{
		area.comparableSize = radius * radius;
		area.size = radius;
	}

	template<typename T>
	inline bool almostEquals(T a, T b)
	{
		return std::fabs(a - b) < std::numeric_limits<T>::epsilon();
	}

	template<typename T>
	inline bool addToContainer(std::vector<T> &container, T value)
	{
		container.push_back(value);
		return true;
	}

	inline void ensureAnyWorld(std::unordered_set<int> &worlds)
	{
		if (worlds.empty())
		{
			worlds.insert(-1);
		}
	}

	inline bool isItemInWorld(const std::unordered_set<int> &worlds, int worldId)
	{
		return worldId == -1 || worlds.empty() || worlds.find(worldId) != worlds.end() || worlds.find(-1) != worlds.end();
	}

	template<typename T>
	inline bool isItemStatic(const T &item)
	{
		return item.comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF && item.originalComparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF;
	}

	template<typename T>
	inline void setItemStatic(T &item, bool enabled)
	{
		if (enabled)
		{
			if (item.comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF && item.originalComparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
			{
				item.originalComparableStreamDistance = item.comparableStreamDistance;
				item.comparableStreamDistance = -1.0f;
			}
			return;
		}
		if (isItemStatic(item))
		{
			item.comparableStreamDistance = item.originalComparableStreamDistance;
			item.originalComparableStreamDistance = -1.0f;
		}
	}

	template<typename T>
	inline void setItemStreamDistance(T &item, float streamDistance)
	{
		const float comparableStreamDistance = streamDistance < STREAMER_STATIC_DISTANCE_CUTOFF ? streamDistance : streamDistance * streamDistance;
		item.streamDistance = streamDistance;
		if (item.originalComparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF && comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF)
		{
			item.originalComparableStreamDistance = comparableStreamDistance;
			return;
		}
		item.comparableStreamDistance = comparableStreamDistance;
	}

	template<typename T>
	inline bool addToContainer(std::unordered_set<T> &container, T value)
	{
		if (value >= 0)
		{
			container.insert(value);
			return true;
		}
		else
		{
			container.clear();
		}
		return false;
	}

	template<std::size_t N, typename T>
	inline bool addToContainer(std::bitset<N> &container, T value)
	{
		if (value < 0)
		{
			container.set();
		}
		else if (static_cast<std::size_t>(value) >= N)
		{
			container.reset();
		}
		else
		{
			container.set(static_cast<std::size_t>(value));
			return true;
		}
		return false;
	}

	template<typename T>
	inline int getFirstValueInContainer(const std::vector<T> &container)
	{
		if (!container.empty())
		{
			return container.front();
		}
		return 0;
	}

	template<typename T>
	inline int getFirstValueInContainer(const std::unordered_set<T> &container)
	{
		const auto& i = container.begin();
		if (i != container.end())
		{
			return *i;
		}
		return -1;
	}

	template<std::size_t N>
	inline int getFirstValueInContainer(const std::bitset<N> &container)
	{
		if (container.any())
		{
			if (container.all())
			{
				return -1;
			}
			for (std::size_t i = 0; i < N; ++i)
			{
				if (container.test(i))
				{
					return i;
				}
			}
		}
		return INVALID_PLAYER_ID;
	}

	template<typename T>
	inline bool setFirstValueInContainer(std::vector<T> &container, T value)
	{
		container.clear();
		return addToContainer(container, value);
	}

	template<typename T>
	inline void setOnlyValueInContainer(std::unordered_set<T> &container, T value)
	{
		if (value < 0)
		{
			if (!container.empty())
			{
				container.clear();
			}
			return;
		}
		if (container.size() == 1 && *container.begin() == value)
		{
			return;
		}
		container.clear();
		container.insert(value);
	}

	template<typename T>
	inline bool setFirstValueInContainer(std::unordered_set<T> &container, T value)
	{
		container.clear();
		return addToContainer(container, value);
	}

	template<std::size_t N, typename T>
	inline bool setFirstValueInContainer(std::bitset<N> &container, T value)
	{
		container.reset();
		return addToContainer(container, value);
	}

	template<typename T>
	inline bool isInContainer(const std::vector<T> &container, const T value)
	{
		if (std::find(container.begin(), container.end(), value) != container.end())
		{
			return true;
		}
		return false;
	}

	template<typename T>
	inline bool isInContainer(const std::unordered_set<T> &container, const T value)
	{
		if (value >= 0)
		{
			if (container.find(value) != container.end())
			{
				return true;
			}
		}
		else
		{
			if (container.empty())
			{
				return true;
			}
		}
		return false;
	}

	template<std::size_t N, typename T>
	inline bool isInContainer(const std::bitset<N> &container, const T value)
	{
		if (value >= 0 && static_cast<std::size_t>(value) < N)
		{
			if (container[static_cast<std::size_t>(value)])
			{
				return true;
			}
		}
		else
		{
			if (container.count() == N)
			{
				return true;
			}
		}
		return false;
	}

	template<typename T>
	inline bool isContainerWithinContainer(const std::unordered_set<T> &mainContainer, const std::unordered_set<T> &overlappingContainer)
	{
		const std::unordered_set<T> &smaller = mainContainer.size() < overlappingContainer.size() ? mainContainer : overlappingContainer;
		const std::unordered_set<T> &larger = mainContainer.size() < overlappingContainer.size() ? overlappingContainer : mainContainer;
		for (typename std::unordered_set<T>::const_iterator s = smaller.begin(); s != smaller.end(); ++s)
		{
			if (larger.find(*s) != larger.end())
			{
				return true;
			}
		}
		return false;
	}

	template<typename T>
	inline bool removeFromContainer(std::vector<T> &container, T value)
	{
		typename std::vector<T>::iterator i = std::find(container.begin(), container.end(), value);
		if (i != container.end())
		{
			container.erase(i);
			return true;
		}
		return false;
	}

	template<typename T>
	inline bool removeFromContainer(std::unordered_set<T> &container, T value)
	{
		if (value >= 0)
		{
			container.erase(value);
			return true;
		}
		else
		{
			container.clear();
		}
		return false;
	}

	template<std::size_t N, typename T>
	inline bool removeFromContainer(std::bitset<N> &container, T value)
	{
		if (value >= 0 && static_cast<std::size_t>(value) < N)
		{
			container.reset(static_cast<std::size_t>(value));
			return true;
		}
		else
		{
			container.reset();
		}
		return false;
	}

	inline void setItemFilters(Item::Area &area, cell world, cell interior, cell player)
	{
		addToContainer(area.worlds, static_cast<int>(world));
		addToContainer(area.interiors, static_cast<int>(interior));
		addToContainer(area.players, static_cast<int>(player));
	}

	template<typename T>
	inline void setItemFilters(T &item, cell world, cell interior, cell player, cell area)
	{
		addToContainer(item.worlds, static_cast<int>(world));
		addToContainer(item.interiors, static_cast<int>(interior));
		addToContainer(item.players, static_cast<int>(player));
		addToContainer(item.areas, static_cast<int>(area));
	}
}

#endif
