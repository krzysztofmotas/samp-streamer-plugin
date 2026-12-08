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

#ifndef PLAYER_H
#define PLAYER_H

#include "cell.h"
#include "identifier.h"
#include "network-pacer.h"
#include "streaming/existing-items.h"
#include "streaming/streamed-ids.h"

struct Player
{
	Player(int id);

	int activeCheckpoint;
	int activeRaceCheckpoint;
	std::size_t chunkTickCount[STREAMER_MAX_TYPES];
	std::size_t chunkTickRate[STREAMER_MAX_TYPES];
	std::size_t currentVisibleObjects;
	std::size_t currentVisibleTextLabels;
	int delayedCheckpoint;
	int delayedRaceCheckpoint;
	bool delayedUpdate;
	bool delayedUpdateFreeze;
	std::chrono::steady_clock::time_point delayedUpdateTime;
	int delayedUpdateType;
	int interiorId;
	int language = 0;
	std::size_t maxVisibleMapIcons;
	std::size_t maxVisibleObjects;
	std::size_t maxVisiblePickups;
	std::size_t maxVisibleTextLabels;
	int playerId;
	Eigen::Vector3f position;
	float radiusMultipliers[STREAMER_MAX_TYPES];
	int references;
	bool requestingClass;
	std::size_t tickCount;
	std::size_t tickRate;
	bool updateUsingCameraPosition;
	bool updateWhenIdle;
	int visibleCheckpoint;
	int visibleRaceCheckpoint;
	int worldId;

	std::bitset<STREAMER_MAX_TYPES> enabledItems;
	std::bitset<STREAMER_MAX_TYPES> processingChunks;

	Item::Bimap<Item::SharedMapIcon>::Type discoveredMapIcons;
	Item::Bimap<Item::SharedObject>::Type discoveredObjects;
	Item::Bimap<Item::SharedPickup>::Type discoveredPickups;
	Item::Bimap<Item::SharedTextLabel>::Type discoveredTextLabels;

	Streaming::ExistingItems existingMapIcons;
	Streaming::ExistingItems existingObjects;
	Streaming::ExistingItems existingPickups;
	Streaming::ExistingItems existingTextLabels;

	std::unordered_set<int> internalAreas;
	std::unordered_map<int, int> internalMapIcons;
	std::unordered_map<int, int> internalObjects;
	std::unordered_map<int, int> internalObjectsReverse;
	std::unordered_map<int, int> internalPickups;
	std::unordered_map<int, int> internalPickupsReverse;
	std::unordered_map<int, int> internalTextLabels;

	Streaming::StreamedIds streamedMapIconIds;
	Streaming::StreamedIds streamedObjectIds;
	Streaming::StreamedIds streamedPickupIds;
	Streaming::StreamedIds streamedTextLabelIds;

	inline void insertInternalMapIcon(int streamerId, int internalId)
	{
		internalMapIcons.insert(std::make_pair(streamerId, internalId));
		streamedMapIconIds.set(streamerId);
	}

	inline std::unordered_map<int, int>::iterator eraseInternalMapIcon(std::unordered_map<int, int>::iterator i)
	{
		streamedMapIconIds.reset(i->first);
		return internalMapIcons.erase(i);
	}

	inline void insertInternalTextLabel(int streamerId, int internalId)
	{
		internalTextLabels.insert(std::make_pair(streamerId, internalId));
		streamedTextLabelIds.set(streamerId);
	}

	inline std::unordered_map<int, int>::iterator eraseInternalTextLabel(std::unordered_map<int, int>::iterator i)
	{
		streamedTextLabelIds.reset(i->first);
		return internalTextLabels.erase(i);
	}

	inline void insertInternalObject(int streamerId, int internalId)
	{
		internalObjects.insert(std::make_pair(streamerId, internalId));
		internalObjectsReverse.insert(std::make_pair(internalId, streamerId));
		streamedObjectIds.set(streamerId);
	}

	inline std::unordered_map<int, int>::iterator eraseInternalObject(std::unordered_map<int, int>::iterator i)
	{
		internalObjectsReverse.erase(i->second);
		streamedObjectIds.reset(i->first);
		return internalObjects.erase(i);
	}

	inline void updateInternalObject(std::unordered_map<int, int>::iterator i, int newInternalId)
	{
		internalObjectsReverse.erase(i->second);
		i->second = newInternalId;
		internalObjectsReverse.insert(std::make_pair(newInternalId, i->first));
	}

	inline void insertInternalPickup(int streamerId, int internalId)
	{
		internalPickups.insert(std::make_pair(streamerId, internalId));
		internalPickupsReverse.insert(std::make_pair(internalId, streamerId));
		streamedPickupIds.set(streamerId);
	}

	inline std::unordered_map<int, int>::iterator eraseInternalPickup(std::unordered_map<int, int>::iterator i)
	{
		internalPickupsReverse.erase(i->second);
		streamedPickupIds.reset(i->first);
		return internalPickups.erase(i);
	}

	inline void updateInternalPickup(std::unordered_map<int, int>::iterator i, int newInternalId)
	{
		internalPickupsReverse.erase(i->second);
		i->second = newInternalId;
		internalPickupsReverse.insert(std::make_pair(newInternalId, i->first));
	}

	inline std::size_t countPendingChunkItems() const
	{
		return discoveredMapIcons.size() + discoveredObjects.size() + discoveredTextLabels.size() + removedMapIcons.size() + removedObjects.size() + removedTextLabels.size();
	}

	NetworkBudget networkBudget;

	std::unordered_set<int> removedMapIcons;
	std::unordered_set<int> removedObjects;
	std::unordered_set<int> removedPickups;
	std::unordered_set<int> removedTextLabels;

	Identifier mapIconIdentifier;

	EIGEN_MAKE_ALIGNED_OPERATOR_NEW
};

#endif
