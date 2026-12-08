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

#include "main.h"

#include "streamer.h"
#include "core.h"
#include "profiler.h"
#include "streaming/conditions.h"
#include "streaming/item-traits.h"

Streamer::Streamer()
{
	averageElapsedTime = 0.0f;
	lastUpdateTime = 0.0f;
	tickCount = 0;
	tickRate = 50;
	velocityBoundaries = std::make_tuple(0.25f, 7.5f);
}

void Streamer::calculateAverageElapsedTime()
{
	std::chrono::steady_clock::time_point currentTime = std::chrono::steady_clock::now();
	static std::chrono::steady_clock::time_point lastRecordedTime;
	static Eigen::Array<float, 5, 1> recordedTimes = Eigen::Array<float, 5, 1>::Zero();
	if (lastRecordedTime.time_since_epoch().count())
	{
		if (!(recordedTimes > 0).all())
		{
			std::chrono::duration<float> elapsedTime = currentTime - lastRecordedTime;
			recordedTimes[(recordedTimes > 0).count()] = elapsedTime.count();
		}
		else
		{
			averageElapsedTime = recordedTimes.mean() * 50.0f;
			recordedTimes.setZero();
		}
	}
	lastRecordedTime = currentTime;
}

void Streamer::startAutomaticUpdate()
{
	Profiler::Scope profilerScope(Profiler::SECTION_AUTOMATIC_UPDATE);
	{
		Profiler::Scope profilerScope(Profiler::SECTION_UNRELIABLE_UPDATES);
		core->getUnreliableUpdates()->settle();
	}
	if (!core->getData()->interfaces.empty())
	{
		std::chrono::steady_clock::time_point currentTime = std::chrono::steady_clock::now();
		if (!core->getData()->players.empty())
		{
			bool updatedActiveItems = false;
			for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
			{
				if (++p->second.tickCount >= p->second.tickRate)
				{
					if (!updatedActiveItems)
					{
						processActiveItems();
						updatedActiveItems = true;
					}
					if (!p->second.delayedUpdate)
					{
						performPlayerUpdate(p->second, true);
					}
					else
					{
						startManualUpdate(p->second, p->second.delayedUpdateType);
					}
					p->second.tickCount = 0;
				}
				if (core->getItemStreamer()->getChunkStreamingEnabled() && p->second.processingChunks.any())
				{
					if (!updatedActiveItems)
					{
						processActiveItems();
						updatedActiveItems = true;
					}
					core->getItemStreamer()->performPlayerChunkUpdate(p->second, true);
				}
			}
		}
		else
		{
			processActiveItems();
		}
		if (++tickCount >= tickRate)
		{
			for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
			{
				std::vector<SharedCell> cells;
				core->getGrid()->findMinimalCellsForPlayer(p->second, cells);

				for (std::vector<int>::const_iterator t = core->getData()->typePriority.begin(); t != core->getData()->typePriority.end(); ++t)
				{
					switch (*t)
					{
						case STREAMER_TYPE_ACTOR:
						{
							if (!core->getData()->actors.empty() && p->second.enabledItems[STREAMER_TYPE_ACTOR])
							{
								discoverActors(p->second, cells);
							}
							break;
						}
					}
				}
			}

			for (std::vector<int>::const_iterator t = core->getData()->typePriority.begin(); t != core->getData()->typePriority.end(); ++t)
			{
				switch (*t)
				{
					case STREAMER_TYPE_ACTOR:
					{
						Utility::processPendingDestroyedActors();
						streamActors();
						break;
					}
				}
			}
			executeCallbacks();
			tickCount = 0;
		}
		calculateAverageElapsedTime();
		lastUpdateTime = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - currentTime).count();
	}
}

void Streamer::startManualUpdate(Player &player, int type)
{
	Profiler::Scope profilerScope(Profiler::SECTION_MANUAL_UPDATE);
	std::bitset<STREAMER_MAX_TYPES> enabledItems = player.enabledItems;
	if (player.delayedUpdate)
	{
		if (player.delayedUpdateTime.time_since_epoch() <= std::chrono::steady_clock::now().time_since_epoch())
		{
			if (player.delayedUpdateFreeze)
			{
				ompgdk::TogglePlayerControllable(player.playerId, true);
			}
			player.delayedUpdate = false;
		}
	}
	if (type >= 0 && type < STREAMER_MAX_TYPES)
	{
		bool typeEnabled = player.enabledItems[type];
		player.enabledItems.reset();
		player.enabledItems.set(type, typeEnabled);
	}
	processActiveItems();
	performPlayerUpdate(player, false);
	if (core->getItemStreamer()->getChunkStreamingEnabled())
	{
		core->getItemStreamer()->performPlayerChunkUpdate(player, false);
	}
	player.enabledItems = enabledItems;
}

void Streamer::performPlayerUpdate(Player &player, bool automatic)
{
	Profiler::Scope profilerScope(Profiler::SECTION_PLAYER_UPDATE);
	Eigen::Vector3f delta = Eigen::Vector3f::Zero(), position = player.position;
	bool update = true, idle = false;
	if (automatic)
	{
		player.interiorId = ompgdk::GetPlayerInterior(player.playerId);
		player.worldId = ompgdk::GetPlayerVirtualWorld(player.playerId);
		if (!player.updateUsingCameraPosition)
		{
			int state = ompgdk::GetPlayerState(player.playerId);
			if ((state != PlayerState::PlayerState_None && state != PlayerState::PlayerState_Wasted) || (state == PlayerState::PlayerState_Spectating && !player.requestingClass))
			{
				if (!Utility::readPlayerStreamPosition(player))
				{
					update = false;
				}
				else if (player.position != position)
				{
					position = player.position;
					Eigen::Vector3f velocity = Eigen::Vector3f::Zero();
					if (state == PlayerState::PlayerState_OnFoot)
					{
						ompgdk::GetPlayerVelocity(player.playerId, &velocity[0], &velocity[1], &velocity[2]);
					}
					else if (state == PlayerState::PlayerState_Driver || state == PlayerState::PlayerState_Passenger)
					{
						ompgdk::GetVehicleVelocity(ompgdk::GetPlayerVehicleID(player.playerId), &velocity[0], &velocity[1], &velocity[2]);
					}
					float velocityNorm = velocity.squaredNorm();
					if (velocityNorm > std::get<0>(velocityBoundaries) && velocityNorm < std::get<1>(velocityBoundaries))
					{
						delta = velocity * averageElapsedTime;
					}
				}
				else
				{
					update = player.updateWhenIdle;
					idle = true;
				}
			}
			else
			{
				update = false;
			}
		}
		else
		{
			if (!Utility::readPlayerStreamPosition(player))
			{
				update = false;
			}
		}
		if (player.delayedCheckpoint)
		{
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.find(player.delayedCheckpoint);
			if (c != core->getData()->checkpoints.end())
			{
				ompgdk::SetPlayerCheckpoint(player.playerId, c->second->position[0], c->second->position[1], c->second->position[2], c->second->size);
				if (c->second->streamCallbacks)
				{
					streamInCallbacks.push_back(std::make_tuple(STREAMER_TYPE_CP, c->first, player.playerId));
				}
				player.visibleCheckpoint = c->first;
			}
			player.delayedCheckpoint = 0;
		}
		else if (player.delayedRaceCheckpoint)
		{
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.find(player.delayedRaceCheckpoint);
			if (r != core->getData()->raceCheckpoints.end())
			{
				ompgdk::SetPlayerRaceCheckpoint(player.playerId, r->second->type, r->second->position[0], r->second->position[1], r->second->position[2], r->second->next[0], r->second->next[1], r->second->next[2], r->second->size);
				if (r->second->streamCallbacks)
				{
					streamInCallbacks.push_back(std::make_tuple(STREAMER_TYPE_RACE_CP, r->first, player.playerId));
				}
				player.visibleRaceCheckpoint = r->first;
			}
			player.delayedRaceCheckpoint = 0;
		}
	}
	std::vector<SharedCell> cells;
	if (update)
	{
		core->getGrid()->findAllCellsForPlayer(player, cells);
	}
	else
	{
		core->getGrid()->findMinimalCellsForPlayer(player, cells);
	}
	if (!cells.empty())
	{
		if (!delta.isZero())
		{
			player.position += delta;
		}
		for (std::vector<int>::const_iterator t = core->getData()->typePriority.begin(); t != core->getData()->typePriority.end(); ++t)
		{
			if (update)
			{
				switch (*t)
				{
					case STREAMER_TYPE_OBJECT:
					{
						if (!core->getData()->objects.empty() && player.enabledItems[STREAMER_TYPE_OBJECT])
						{
							core->getItemStreamer()->updateItems<Streaming::ObjectTraits>(player, cells, !core->getItemStreamer()->getChunkStreamingEnabled());
						}
						break;
					}
					case STREAMER_TYPE_CP:
					{
						if (!core->getData()->checkpoints.empty() && player.enabledItems[STREAMER_TYPE_CP])
						{
							processSingleVisibleItem<Streaming::CheckpointTraits>(player, cells);
						}
						break;
					}
					case STREAMER_TYPE_RACE_CP:
					{
						if (!core->getData()->raceCheckpoints.empty() && player.enabledItems[STREAMER_TYPE_RACE_CP])
						{
							processSingleVisibleItem<Streaming::RaceCheckpointTraits>(player, cells);
						}
						break;
					}
					case STREAMER_TYPE_PICKUP:
					{
						if (!core->getData()->pickups.empty() && player.enabledItems[STREAMER_TYPE_PICKUP])
						{
							core->getItemStreamer()->updateItems<Streaming::PickupTraits>(player, cells, true);
						}
						break;
					}
					case STREAMER_TYPE_MAP_ICON:
					{
						if (!core->getData()->mapIcons.empty() && player.enabledItems[STREAMER_TYPE_MAP_ICON])
						{
							core->getItemStreamer()->updateItems<Streaming::MapIconTraits>(player, cells, !core->getItemStreamer()->getChunkStreamingEnabled());
						}
						break;
					}
					case STREAMER_TYPE_3D_TEXT_LABEL:
					{
						if (!core->getData()->textLabels.empty() && player.enabledItems[STREAMER_TYPE_3D_TEXT_LABEL])
						{
							core->getItemStreamer()->updateItems<Streaming::TextLabelTraits>(player, cells, !core->getItemStreamer()->getChunkStreamingEnabled());
						}
						break;
					}
					case STREAMER_TYPE_AREA:
					{
						if (!core->getData()->areas.empty() && player.enabledItems[STREAMER_TYPE_AREA])
						{
							if (!delta.isZero())
							{
								player.position = position;
							}
							processAreas(player, cells);
							if (!delta.isZero())
							{
								player.position += delta;
							}
						}
						break;
					}
				}
			}
		}
		if (!update && idle && !core->getData()->pickups.empty() && player.enabledItems[STREAMER_TYPE_PICKUP])
		{
			core->getItemStreamer()->updateItems<Streaming::PickupTraits>(player, cells, true);
		}
		if (!delta.isZero())
		{
			player.position = position;
		}
	}
}

static bool doesStreamedItemExist(int type, int id)
{
	switch (type)
	{
		case STREAMER_TYPE_OBJECT:
		{
			return core->getData()->objects.find(id) != core->getData()->objects.end();
		}
		case STREAMER_TYPE_PICKUP:
		{
			return core->getData()->pickups.find(id) != core->getData()->pickups.end();
		}
		case STREAMER_TYPE_CP:
		{
			return core->getData()->checkpoints.find(id) != core->getData()->checkpoints.end();
		}
		case STREAMER_TYPE_RACE_CP:
		{
			return core->getData()->raceCheckpoints.find(id) != core->getData()->raceCheckpoints.end();
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			return core->getData()->mapIcons.find(id) != core->getData()->mapIcons.end();
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			return core->getData()->textLabels.find(id) != core->getData()->textLabels.end();
		}
	}
	return true;
}

static void executeAreaCallbacks(std::multimap<int, std::tuple<int, int> > &pendingCallbacks, const char *publicName)
{
	if (pendingCallbacks.empty())
	{
		return;
	}
	std::multimap<int, std::tuple<int, int> > callbacks;
	std::swap(pendingCallbacks, callbacks);
	for (std::multimap<int, std::tuple<int, int> >::reverse_iterator c = callbacks.rbegin(); c != callbacks.rend(); ++c)
	{
		if (core->getData()->areas.find(std::get<0>(c->second)) == core->getData()->areas.end())
		{
			continue;
		}
		for (std::set<AMX*>::iterator i = core->getData()->interfaces.begin(); i != core->getData()->interfaces.end(); ++i)
		{
			int amxIndex = 0;
			if (!amx_FindPublic(*i, publicName, &amxIndex))
			{
				amx_Push(*i, static_cast<cell>(std::get<0>(c->second)));
				amx_Push(*i, static_cast<cell>(std::get<1>(c->second)));
				amx_Exec(*i, NULL, amxIndex);
			}
		}
	}
}

static void executeStreamCallbacks(std::vector<std::tuple<int, int, int> > &pendingCallbacks, const char *publicName)
{
	if (pendingCallbacks.empty())
	{
		return;
	}
	std::vector<std::tuple<int, int, int> > callbacks;
	std::swap(pendingCallbacks, callbacks);
	for (std::vector<std::tuple<int, int, int> >::const_iterator c = callbacks.begin(); c != callbacks.end(); ++c)
	{
		if (!doesStreamedItemExist(std::get<0>(*c), std::get<1>(*c)))
		{
			continue;
		}
		for (std::set<AMX*>::iterator i = core->getData()->interfaces.begin(); i != core->getData()->interfaces.end(); ++i)
		{
			int amxIndex = 0;
			if (!amx_FindPublic(*i, publicName, &amxIndex))
			{
				amx_Push(*i, static_cast<cell>(std::get<2>(*c)));
				amx_Push(*i, static_cast<cell>(std::get<1>(*c)));
				amx_Push(*i, static_cast<cell>(std::get<0>(*c)));
				amx_Exec(*i, NULL, amxIndex);
			}
		}
	}
}

void Streamer::executeCallbacks()
{
	Profiler::Scope profilerScope(Profiler::SECTION_CALLBACKS);
	executeAreaCallbacks(areaLeaveCallbacks, "OnPlayerLeaveDynamicArea");
	executeAreaCallbacks(areaEnterCallbacks, "OnPlayerEnterDynamicArea");
	if (!objectMoveCallbacks.empty())
	{
		std::vector<int> callbacks;
		std::swap(objectMoveCallbacks, callbacks);
		for (std::vector<int>::const_iterator c = callbacks.begin(); c != callbacks.end(); ++c)
		{
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(*c);
			if (o != core->getData()->objects.end())
			{
				for (std::set<AMX*>::iterator i = core->getData()->interfaces.begin(); i != core->getData()->interfaces.end(); ++i)
				{
					int amxIndex = 0;
					if (!amx_FindPublic(*i, "OnDynamicObjectMoved", &amxIndex))
					{
						amx_Push(*i, static_cast<cell>(*c));
						amx_Exec(*i, NULL, amxIndex);
					}
				}
			}
		}
	}
	executeStreamCallbacks(streamInCallbacks, "Streamer_OnItemStreamIn");
	executeStreamCallbacks(streamOutCallbacks, "Streamer_OnItemStreamOut");
}

template<typename Traits>
void Streamer::processSingleVisibleItem(Player &player, const std::vector<SharedCell> &cells)
{
	Profiler::Scope profilerScope(Traits::processSection);
	int &visibleItem = Traits::visibleItem(player);
	const float radiusMultiplier = player.radiusMultipliers[Traits::type];
	const typename Traits::SharedItem *bestItem = nullptr;
	float bestDistance = 0.0f;
	bool visibleItemSeen = false;
	auto considerItem = [&](const typename Traits::SharedItem &item)
	{
		const int itemId = Traits::id(*item);
		float distance = 0.0f;
		if (itemId == visibleItem)
		{
			visibleItemSeen = true;
		}
		if (!Streaming::isItemInStreamRange<Traits>(player, *item, radiusMultiplier, distance))
		{
			if (itemId == visibleItem)
			{
				Traits::hide(player);
				if (item->streamCallbacks)
				{
					streamOutCallbacks.push_back(std::make_tuple(Traits::type, itemId, player.playerId));
				}
				visibleItem = 0;
			}
			return;
		}
		if (!bestItem || item->priority > (*bestItem)->priority || (item->priority == (*bestItem)->priority && distance < bestDistance))
		{
			bestItem = &item;
			bestDistance = distance;
		}
	};
	for (std::vector<SharedCell>::const_iterator c = cells.begin(); c != cells.end(); ++c)
	{
		const std::vector<typename Traits::SharedItem> &cellItems = Traits::cellItems(**c).get();
		for (typename std::vector<typename Traits::SharedItem>::const_iterator i = cellItems.begin(); i != cellItems.end(); ++i)
		{
			considerItem(*i);
		}
	}
	if (visibleItem && !visibleItemSeen)
	{
		typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator i = Traits::items().find(visibleItem);
		if (i != Traits::items().end())
		{
			considerItem(i->second);
		}
	}
	if (!bestItem)
	{
		return;
	}
	const int bestItemId = Traits::id(**bestItem);
	if (bestItemId == visibleItem)
	{
		return;
	}
	if (visibleItem)
	{
		Traits::hide(player);
		typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator i = Traits::items().find(visibleItem);
		if (i != Traits::items().end() && i->second->streamCallbacks)
		{
			streamOutCallbacks.push_back(std::make_tuple(Traits::type, visibleItem, player.playerId));
		}
	}
	Traits::delayedItem(player) = bestItemId;
}

void Streamer::discoverActors(Player &player, const std::vector<SharedCell> &cells)
{
	Profiler::Scope profilerScope(Profiler::SECTION_DISCOVER_ACTORS);
	if (!ompgdk::IsPlayerNPC(player.playerId))
	{
		for (std::vector<SharedCell>::const_iterator c = cells.begin(); c != cells.end(); ++c)
		{
			for (std::vector<Item::SharedActor>::const_iterator a = (*c)->actors.get().begin(); a != (*c)->actors.get().end(); ++a)
			{
				for (std::unordered_set<int>::const_iterator w = (*a)->worlds.begin(); w != (*a)->worlds.end(); ++w)
				{
					if (player.worldId != *w && *w != -1)
					{
						continue;
					}

					std::unordered_map<std::pair<int, int>, Item::SharedActor, pair_hash>::iterator d = core->getData()->discoveredActors.find(std::make_pair((*a)->actorId, *w));
					if (d == core->getData()->discoveredActors.end())
					{
						const int playerWorldId = *w == -1 ? -1 : player.worldId;
						if (Streaming::doesPlayerSatisfyConditions((*a)->players, player.playerId, (*a)->interiors, player.interiorId, (*a)->worlds, playerWorldId, (*a)->areas, player.internalAreas, (*a)->inverseAreaChecking))
						{
							if ((*a)->comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF || boost::geometry::comparable_distance(player.position, Eigen::Vector3f((*a)->position + (*a)->positionOffset)) < ((*a)->comparableStreamDistance * player.radiusMultipliers[STREAMER_TYPE_ACTOR]))
							{
								core->getData()->discoveredActors.insert(std::make_pair(std::make_pair((*a)->actorId, *w), *a));
							}
						}
					}
				}
			}
		}
	}
}

void Streamer::streamActors()
{
	Profiler::Scope profilerScope(Profiler::SECTION_STREAM_ACTORS);
	std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin();
	while (i != core->getData()->internalActors.end())
	{
		std::unordered_map<std::pair<int, int>, Item::SharedActor, pair_hash>::iterator d = core->getData()->discoveredActors.find(i->first);
		if (d == core->getData()->discoveredActors.end())
		{
			ompgdk::DestroyActor(i->second);
			i = core->getData()->internalActors.erase(i);
		}
		else
		{
			core->getData()->discoveredActors.erase(d);
			++i;
		}
	}
	std::multimap<int, std::pair<int, Item::SharedActor> > sortedActors;
	for (std::unordered_map<std::pair<int, int>, Item::SharedActor, pair_hash>::iterator d = core->getData()->discoveredActors.begin(); d != core->getData()->discoveredActors.end(); ++d)
	{
		sortedActors.insert(std::make_pair(d->second->priority, std::make_pair(d->first.second, d->second)));
	}
	core->getData()->discoveredActors.clear();
	for (std::multimap<int, std::pair<int, Item::SharedActor> >::iterator s = sortedActors.begin(); s != sortedActors.end(); ++s)
	{
		if (core->getData()->internalActors.size() == core->getData()->getGlobalMaxVisibleItems(STREAMER_TYPE_ACTOR))
		{
			break;
		}
		int internalId = ompgdk::CreateActor(s->second.second->modelId, s->second.second->position[0], s->second.second->position[1], s->second.second->position[2], s->second.second->rotation);
		if (internalId == INVALID_ACTOR_ID)
		{
			break;
		}
		ompgdk::SetActorInvulnerable(internalId, s->second.second->invulnerable);
		ompgdk::SetActorHealth(internalId, s->second.second->health);
		ompgdk::SetActorVirtualWorld(internalId, s->second.first);
		if (s->second.second->anim)
		{
			ompgdk::ApplyActorAnimation(internalId, s->second.second->anim->lib.c_str(), s->second.second->anim->name.c_str(), s->second.second->anim->delta, s->second.second->anim->loop, s->second.second->anim->lockx, s->second.second->anim->locky, s->second.second->anim->freeze, s->second.second->anim->time);
		}
		core->getData()->internalActors.insert(std::make_pair(std::make_pair(s->second.second->actorId, s->second.first), internalId));
	}
}

void Streamer::processAreas(Player &player, const std::vector<SharedCell> &cells)
{
	Profiler::Scope profilerScope(Profiler::SECTION_AREAS);
	const int state = ompgdk::GetPlayerState(player.playerId);
	for (std::vector<SharedCell>::const_iterator c = cells.begin(); c != cells.end(); ++c)
	{
		const std::vector<Item::SharedArea> &cellAreas = (*c)->areas.get();
		for (std::vector<Item::SharedArea>::const_iterator a = cellAreas.begin(); a != cellAreas.end(); ++a)
		{
			if (Utility::isPointInAreaBounds(player.position, **a))
			{
				processPlayerArea(player, *a, state);
			}
		}
	}
	if (player.internalAreas.empty())
	{
		return;
	}
	pendingAreaIds.assign(player.internalAreas.begin(), player.internalAreas.end());
	for (std::vector<int>::const_iterator i = pendingAreaIds.begin(); i != pendingAreaIds.end(); ++i)
	{
		std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.find(*i);
		if (a == core->getData()->areas.end())
		{
			continue;
		}
		const Cell *areaCell = a->second->cell.get();
		const bool inCells = !areaCell || std::find_if(cells.begin(), cells.end(), [areaCell](const SharedCell &cell) { return cell.get() == areaCell; }) != cells.end();
		if (inCells && Utility::isPointInAreaBounds(player.position, *a->second))
		{
			continue;
		}
		processPlayerArea(player, a->second, state);
	}
}

bool Streamer::processPlayerArea(Player &player, const Item::SharedArea &a, const int state)
{
	bool inArea = false;
	if (Streaming::doesPlayerSatisfyConditions(a->players, player.playerId, a->interiors, player.interiorId, a->worlds, player.worldId) && ((!a->spectateMode && state != PlayerState::PlayerState_Spectating) || a->spectateMode))
	{
		inArea = Utility::isPointInArea(player.position, a);
	}
	std::unordered_set<int>::iterator foundArea = player.internalAreas.find(a->areaId);
	if (inArea)
	{
		if (foundArea == player.internalAreas.end())
		{
			player.internalAreas.insert(a->areaId);
			areaEnterCallbacks.insert(std::make_pair(a->priority, std::make_tuple(a->areaId, player.playerId)));
		}
	}
	else
	{
		if (foundArea != player.internalAreas.end())
		{
			player.internalAreas.erase(foundArea);
			areaLeaveCallbacks.insert(std::make_pair(a->priority, std::make_tuple(a->areaId, player.playerId)));
		}
	}
	return inArea;
}

void Streamer::processActiveItems()
{
	Profiler::Scope profilerScope(Profiler::SECTION_ACTIVE_ITEMS);
	attachmentCache.reset();
	if (!movingObjects.empty())
	{
		processMovingObjects();
	}
	if (!attachedAreas.empty())
	{
		processAttachedAreas();
	}
	if (!attachedObjects.empty())
	{
		processAttachedObjects();
	}
	if (!attachedTextLabels.empty())
	{
		processAttachedTextLabels();
	}
}

void Streamer::processMovingObjects()
{
	Profiler::Scope profilerScope(Profiler::SECTION_MOVING_OBJECTS);
	std::unordered_set<Item::SharedObject>::iterator o = movingObjects.begin();
	while (o != movingObjects.end())
	{
		bool objectFinishedMoving = false;
		if ((*o)->move)
		{
			std::chrono::duration<float, std::milli> elapsedTime = std::chrono::steady_clock::now() - (*o)->move->time;
			if (std::chrono::duration_cast<std::chrono::milliseconds>(elapsedTime).count() < (*o)->move->duration)
			{
				(*o)->position = std::get<1>((*o)->move->position) + (std::get<2>((*o)->move->position) * elapsedTime.count());
				if (!Utility::almostEquals(std::get<0>((*o)->move->rotation).maxCoeff(), -1000.0f))
				{
					(*o)->rotation = std::get<1>((*o)->move->rotation) + (std::get<2>((*o)->move->rotation) * elapsedTime.count());
				}
			}
			else
			{
				(*o)->position = std::get<0>((*o)->move->position);
				if (!Utility::almostEquals(std::get<0>((*o)->move->rotation).maxCoeff(), -1000.0f))
				{
					(*o)->rotation = std::get<0>((*o)->move->rotation);
				}
				(*o)->move.reset();
				objectMoveCallbacks.push_back((*o)->objectId);
				objectFinishedMoving = true;
			}
			if ((*o)->cell && core->getGrid()->hasCellChanged((*o)->cell, Eigen::Vector2f((*o)->position[0], (*o)->position[1])))
			{
				core->getGrid()->removeObject(*o, true);
			}
		}
		if (objectFinishedMoving)
		{
			core->getGrid()->refreshItemSummary<Streaming::ObjectTraits>(*o);
			o = movingObjects.erase(o);
		}
		else
		{
			++o;
		}
	}
}

static bool readAreaAttachSource(Streaming::AttachmentCache &cache, const Item::SharedArea &area, Eigen::Vector3f &location, std::variant<float, Eigen::Vector3f, Eigen::Vector4f> &orientation)
{
	const Item::Area::Attach &attach = *area->attach;
	const bool needsOrientation = !attach.positionOffset.isZero();
	if ((std::get<0>(attach.object) != INVALID_OBJECT_ID && std::get<1>(attach.object) != STREAMER_OBJECT_TYPE_DYNAMIC) || (std::get<0>(attach.object) != INVALID_STREAMER_ID && std::get<1>(attach.object) == STREAMER_OBJECT_TYPE_DYNAMIC))
	{
		switch (std::get<1>(attach.object))
		{
			case STREAMER_OBJECT_TYPE_GLOBAL:
			{
				Eigen::Vector3f rotation = Eigen::Vector3f::Zero();
				const bool valid = ompgdk::GetObjectPos(std::get<0>(attach.object), &location[0], &location[1], &location[2]);
				if (needsOrientation)
				{
					ompgdk::GetObjectRot(std::get<0>(attach.object), &rotation[0], &rotation[1], &rotation[2]);
				}
				orientation = rotation;
				return valid;
			}
			case STREAMER_OBJECT_TYPE_PLAYER:
			{
				Eigen::Vector3f rotation = Eigen::Vector3f::Zero();
				const bool valid = ompgdk::GetPlayerObjectPos(std::get<2>(attach.object), std::get<0>(attach.object), &location[0], &location[1], &location[2]);
				if (needsOrientation)
				{
					ompgdk::GetPlayerObjectRot(std::get<2>(attach.object), std::get<0>(attach.object), &rotation[0], &rotation[1], &rotation[2]);
				}
				orientation = rotation;
				return valid;
			}
			case STREAMER_OBJECT_TYPE_DYNAMIC:
			{
				std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(std::get<0>(attach.object));
				if (o == core->getData()->objects.end())
				{
					return false;
				}
				location = o->second->position;
				orientation = needsOrientation ? o->second->rotation : Eigen::Vector3f(Eigen::Vector3f::Zero());
				return true;
			}
		}
		return false;
	}
	if (attach.player != INVALID_PLAYER_ID)
	{
		int worldId = 0;
		const bool valid = cache.getPlayerPosition(attach.player, location, worldId);
		float heading = 0.0f;
		if (needsOrientation)
		{
			ompgdk::GetPlayerFacingAngle(attach.player, &heading);
		}
		orientation = heading;
		return valid;
	}
	if (attach.vehicle != INVALID_VEHICLE_ID)
	{
		int worldId = 0;
		const bool valid = cache.getVehiclePosition(attach.vehicle, location, worldId);
		if (!needsOrientation)
		{
			orientation = 0.0f;
		}
		else if (!cache.isVehicleDriven(attach.vehicle))
		{
			float heading = 0.0f;
			ompgdk::GetVehicleZAngle(attach.vehicle, &heading);
			orientation = heading;
		}
		else
		{
			Eigen::Vector4f quaternion = Eigen::Vector4f::Zero();
			ompgdk::GetVehicleRotationQuat(attach.vehicle, &quaternion[0], &quaternion[1], &quaternion[2], &quaternion[3]);
			orientation = quaternion;
		}
		return valid;
	}
	return false;
}

static std::array<float, 9> getAreaAttachSourceKey(bool valid, const Eigen::Vector3f &location, const std::variant<float, Eigen::Vector3f, Eigen::Vector4f> &orientation)
{
	std::array<float, 9> key = {};
	key[0] = valid ? 1.0f : 0.0f;
	if (!valid)
	{
		return key;
	}
	key[1] = location[0];
	key[2] = location[1];
	key[3] = location[2];
	key[4] = static_cast<float>(orientation.index());
	switch (orientation.index())
	{
		case 0:
		{
			key[5] = std::get<float>(orientation);
			break;
		}
		case 1:
		{
			const Eigen::Vector3f &rotation = std::get<Eigen::Vector3f>(orientation);
			key[5] = rotation[0];
			key[6] = rotation[1];
			key[7] = rotation[2];
			break;
		}
		case 2:
		{
			const Eigen::Vector4f &quaternion = std::get<Eigen::Vector4f>(orientation);
			key[5] = quaternion[0];
			key[6] = quaternion[1];
			key[7] = quaternion[2];
			key[8] = quaternion[3];
			break;
		}
	}
	return key;
}

static void invalidateAttachedAreaPosition(const Item::SharedArea &area)
{
	switch (area->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			std::get<Eigen::Vector2f>(area->attach->position).fill(std::numeric_limits<float>::infinity());
			break;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			std::get<Eigen::Vector3f>(area->attach->position).fill(std::numeric_limits<float>::infinity());
			break;
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			std::get<Box2d>(area->attach->position).min_corner().fill(std::numeric_limits<float>::infinity());
			std::get<Box2d>(area->attach->position).max_corner().fill(std::numeric_limits<float>::infinity());
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			std::get<Box3d>(area->attach->position).min_corner().fill(std::numeric_limits<float>::infinity());
			std::get<Box3d>(area->attach->position).max_corner().fill(std::numeric_limits<float>::infinity());
			break;
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			std::get<Polygon2d>(area->attach->position).clear();
			break;
		}
	}
}

void Streamer::processAttachedAreas()
{
	Profiler::Scope profilerScope(Profiler::SECTION_ATTACHED_AREAS);
	for (std::unordered_set<Item::SharedArea>::const_iterator a = attachedAreas.begin(); a != attachedAreas.end(); ++a)
	{
		const Item::SharedArea &area = *a;
		if (!area->attach)
		{
			continue;
		}
		Eigen::Vector3f location = Eigen::Vector3f::Zero();
		std::variant<float, Eigen::Vector3f, Eigen::Vector4f> orientation(0.0f);
		const bool valid = readAreaAttachSource(attachmentCache, area, location, orientation);
		const std::array<float, 9> source = getAreaAttachSourceKey(valid, location, orientation);
		if (area->attach->sourceKnown && area->attach->source == source)
		{
			continue;
		}
		if (valid)
		{
			Utility::constructAttachedArea(area, orientation, location);
			Utility::updateAreaBounds(area);
			if (area->cell && core->getGrid()->hasCellChanged(area->cell, core->getGrid()->getAreaCentroid(area)))
			{
				core->getGrid()->removeArea(area, true);
			}
		}
		else
		{
			invalidateAttachedAreaPosition(area);
			Utility::updateAreaBounds(area);
		}
		area->attach->source = source;
		area->attach->sourceKnown = true;
	}
}

template<typename T, typename RemoveFromGrid>
static void applyAttachParentState(const std::shared_ptr<T> &item, bool valid, const Eigen::Vector3f &position, int worldId, RemoveFromGrid removeFromGrid)
{
	Utility::setOnlyValueInContainer(item->attach->worlds, worldId);
	if (!valid)
	{
		item->attach->position.fill(std::numeric_limits<float>::infinity());
		return;
	}
	const Eigen::Vector3f previousPosition = item->attach->position;
	item->attach->position = position;
	if (item->cell && !position.isApprox(previousPosition))
	{
		removeFromGrid(item);
	}
}

template<typename T>
static Streaming::AttachParent getPlayerOrVehicleAttachParent(const T &item)
{
	if (item.attach)
	{
		if (item.attach->player != INVALID_PLAYER_ID)
		{
			return Streaming::AttachParent{ Streaming::ATTACH_PARENT_PLAYER, item.attach->player };
		}
		if (item.attach->vehicle != INVALID_VEHICLE_ID)
		{
			return Streaming::AttachParent{ Streaming::ATTACH_PARENT_VEHICLE, item.attach->vehicle };
		}
	}
	return Streaming::AttachParent{ Streaming::ATTACH_PARENT_OTHER, -1 };
}

void Streamer::processAttachedObjects()
{
	Profiler::Scope profilerScope(Profiler::SECTION_ATTACHED_OBJECTS);
	auto removeFromGrid = [](const Item::SharedObject &object)
	{
		core->getGrid()->removeObject(object, true);
	};
	attachedObjects.process(attachmentCache,
		[](const Item::Object &object)
		{
			if (object.attach && object.attach->object != INVALID_STREAMER_ID)
			{
				return Streaming::AttachParent{ Streaming::ATTACH_PARENT_OTHER, -1 };
			}
			return getPlayerOrVehicleAttachParent(object);
		},
		[&](const Item::SharedObject &object, bool valid, const Eigen::Vector3f &position, int worldId)
		{
			applyAttachParentState(object, valid, position, worldId, removeFromGrid);
		},
		[&](const Item::SharedObject &object)
		{
			if (!object->attach)
			{
				return;
			}
			if (object->attach->object == INVALID_STREAMER_ID)
			{
				object->attach->position.fill(std::numeric_limits<float>::infinity());
				return;
			}
			std::unordered_map<int, Item::SharedObject>::iterator parent = core->getData()->objects.find(object->attach->object);
			if (parent == core->getData()->objects.end())
			{
				object->attach->position.fill(std::numeric_limits<float>::infinity());
				return;
			}
			const Eigen::Vector3f previousPosition = object->attach->position;
			object->attach->position = parent->second->position;
			if (object->attach->worlds != parent->second->worlds)
			{
				object->attach->worlds = parent->second->worlds;
			}
			if (object->cell && !object->attach->position.isApprox(previousPosition))
			{
				removeFromGrid(object);
			}
		});
}

void Streamer::processAttachedTextLabels()
{
	Profiler::Scope profilerScope(Profiler::SECTION_ATTACHED_TEXT_LABELS);
	auto removeFromGrid = [](const Item::SharedTextLabel &textLabel)
	{
		core->getGrid()->removeTextLabel(textLabel, true);
	};
	attachedTextLabels.process(attachmentCache,
		[](const Item::TextLabel &textLabel)
		{
			return getPlayerOrVehicleAttachParent(textLabel);
		},
		[&](const Item::SharedTextLabel &textLabel, bool valid, const Eigen::Vector3f &position, int worldId)
		{
			applyAttachParentState(textLabel, valid, position, worldId, removeFromGrid);
		},
		[](const Item::SharedTextLabel &textLabel)
		{
			if (textLabel->attach)
			{
				textLabel->attach->position.fill(std::numeric_limits<float>::infinity());
			}
		});
}
