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

#include "../main.h"

#include "misc.h"
#include "../core.h"
#include "../streaming/item-traits.h"

using namespace Utility;

template<typename Traits>
static typename std::unordered_map<int, typename Traits::SharedItem>::iterator destroyStreamedItem(typename std::unordered_map<int, typename Traits::SharedItem>::iterator item)
{
	Traits::ItemType::identifier.remove(item->first, Traits::items().size());
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		typename Item::Bimap<typename Traits::SharedItem>::Type &discoveredItems = Traits::discoveredItems(p->second);
		typename Item::Bimap<typename Traits::SharedItem>::Type::right_iterator d = discoveredItems.right.find(std::make_tuple(item->first, item->second));
		if (d != discoveredItems.right.end())
		{
			discoveredItems.right.erase(d);
		}
		Traits::existingItems(p->second).remove(item->first);
		std::unordered_map<int, int>::iterator i = Traits::internalItems(p->second).find(item->first);
		if (i != Traits::internalItems(p->second).end())
		{
			Traits::destroy(p->second, i);
		}
		Traits::removedItems(p->second).erase(item->first);
	}
	core->getGrid()->removeItem<Traits>(item->second, false);
	return Traits::items().erase(item);
}

std::unordered_map<int, Item::SharedActor>::iterator Utility::destroyActor(std::unordered_map<int, Item::SharedActor>::iterator a)
{
	Item::Actor::identifier.remove(a->first, core->getData()->actors.size());
	for (std::unordered_set<int>::const_iterator w = a->second->worlds.begin(); w != a->second->worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(a->first, *w));
		if (i != core->getData()->internalActors.end())
		{
			core->getData()->destroyedActors.push_back(i->second);
			core->getData()->internalActors.erase(i);
		}
		std::unordered_map<std::pair<int, int>, Item::SharedActor, pair_hash>::iterator d = core->getData()->discoveredActors.find(std::make_pair(a->first, *w));
		if (d != core->getData()->discoveredActors.end())
		{
			core->getData()->discoveredActors.erase(d);
		}
	}
	core->getGrid()->removeActor(a->second);
	return core->getData()->actors.erase(a);
}

std::unordered_map<int, Item::SharedArea>::iterator Utility::destroyArea(std::unordered_map<int, Item::SharedArea>::iterator a)
{
	Item::Area::identifier.remove(a->first, core->getData()->areas.size());
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		p->second.internalAreas.erase(a->first);
	}
	core->getGrid()->removeArea(a->second);
	return core->getData()->areas.erase(a);
}

std::unordered_map<int, Item::SharedCheckpoint>::iterator Utility::destroyCheckpoint(std::unordered_map<int, Item::SharedCheckpoint>::iterator c)
{
	Item::Checkpoint::identifier.remove(c->first, core->getData()->checkpoints.size());
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		if (p->second.visibleCheckpoint == c->first)
		{
			ompgdk::DisablePlayerCheckpoint(p->first);
			p->second.activeCheckpoint = 0;
			p->second.visibleCheckpoint = 0;
		}
	}
	core->getGrid()->removeCheckpoint(c->second);
	return core->getData()->checkpoints.erase(c);
}

std::unordered_map<int, Item::SharedMapIcon>::iterator Utility::destroyMapIcon(std::unordered_map<int, Item::SharedMapIcon>::iterator m)
{
	return destroyStreamedItem<Streaming::MapIconTraits>(m);
}

std::unordered_map<int, Item::SharedObject>::iterator Utility::destroyObject(std::unordered_map<int, Item::SharedObject>::iterator o)
{
	return destroyStreamedItem<Streaming::ObjectTraits>(o);
}

std::unordered_map<int, Item::SharedPickup>::iterator Utility::destroyPickup(std::unordered_map<int, Item::SharedPickup>::iterator p)
{
	return destroyStreamedItem<Streaming::PickupTraits>(p);
}

void Utility::recreatePlayerPickups(const Item::SharedPickup &pickup)
{
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		std::unordered_map<int, int>::iterator i = p->second.internalPickups.find(pickup->pickupId);
		if (i != p->second.internalPickups.end())
		{
			ompgdk::DestroyPlayerPickup(p->first, i->second);
			int internalId = ompgdk::CreatePlayerPickup(p->first, pickup->modelId, pickup->type, pickup->position[0], pickup->position[1], pickup->position[2], -1);
			if (internalId == INVALID_PICKUP_ID)
			{
				p->second.eraseInternalPickup(i);
			}
			else
			{
				p->second.updateInternalPickup(i, internalId);
			}
		}
	}
}

int Utility::createInternalActor(const Item::Actor &actor, int worldId)
{
	const int internalId = ompgdk::CreateActor(actor.modelId, actor.position[0], actor.position[1], actor.position[2], actor.rotation);
	if (internalId == INVALID_ACTOR_ID)
	{
		return INVALID_ACTOR_ID;
	}
	ompgdk::SetActorInvulnerable(internalId, actor.invulnerable);
	ompgdk::SetActorHealth(internalId, actor.health);
	ompgdk::SetActorVirtualWorld(internalId, worldId);
	if (actor.anim)
	{
		ompgdk::ApplyActorAnimation(internalId, actor.anim->lib.c_str(), actor.anim->name.c_str(), actor.anim->delta, actor.anim->loop, actor.anim->lockx, actor.anim->locky, actor.anim->freeze, actor.anim->time);
	}
	return internalId;
}

int Utility::findPlayerInternalActor(int actorId, const Player &player)
{
	const int worldIds[] = { player.worldId, -1 };
	for (const int worldId : worldIds)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(actorId, worldId));
		if (i != core->getData()->internalActors.end())
		{
			return i->second;
		}
	}
	return INVALID_ACTOR_ID;
}

void Utility::recreateInternalActors(const Item::Actor &actor)
{
	for (std::unordered_set<int>::const_iterator w = actor.worlds.begin(); w != actor.worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(actor.actorId, *w));
		if (i != core->getData()->internalActors.end())
		{
			ompgdk::DestroyActor(i->second);
			i->second = createInternalActor(actor, *w);
		}
	}
}

std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator Utility::destroyRaceCheckpoint(std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r)
{
	Item::RaceCheckpoint::identifier.remove(r->first, core->getData()->raceCheckpoints.size());
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		if (p->second.visibleRaceCheckpoint == r->first)
		{
			ompgdk::DisablePlayerRaceCheckpoint(p->first);
			p->second.activeRaceCheckpoint = 0;
			p->second.visibleRaceCheckpoint = 0;
		}
	}
	core->getGrid()->removeRaceCheckpoint(r->second);
	return core->getData()->raceCheckpoints.erase(r);
}

std::unordered_map<int, Item::SharedTextLabel>::iterator Utility::destroyTextLabel(std::unordered_map<int, Item::SharedTextLabel>::iterator t)
{
	return destroyStreamedItem<Streaming::TextLabelTraits>(t);
}

static const std::string &getTextForLanguage(const std::unordered_map<int, std::string> &languageTexts, const std::string &defaultText, int language)
{
	std::unordered_map<int, std::string>::const_iterator l = languageTexts.find(language);
	if (l != languageTexts.end())
	{
		return l->second;
	}
	return defaultText;
}

const std::string &Utility::getTextLabelTextForLanguage(const Item::SharedTextLabel &textLabel, int language)
{
	return getTextForLanguage(textLabel->languageTexts, textLabel->text, language);
}

const std::string &Utility::getMaterialTextForLanguage(const std::shared_ptr<Item::Object::Material::Text> &materialText, int language)
{
	return getTextForLanguage(materialText->languageTexts, materialText->materialText, language);
}

void Utility::forEachPlayerWithLanguage(std::unordered_map<int, int> Player::*internalItems, int itemId, int language, const std::function<void(Player &player, int internalId)> &callback)
{
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		if (p->second.language != language)
		{
			continue;
		}
		std::unordered_map<int, int>::iterator i = (p->second.*internalItems).find(itemId);
		if (i != (p->second.*internalItems).end())
		{
			callback(p->second, i->second);
		}
	}
}

bool Utility::readPlayerStreamPosition(Player &player)
{
	Eigen::Vector3f position = Eigen::Vector3f::Zero();
	if (player.updateUsingCameraPosition)
	{
		ompgdk::GetPlayerCameraPos(player.playerId, &position[0], &position[1], &position[2]);
	}
	else if (ompgdk::IsPlayerInAnyVehicle(player.playerId))
	{
		ompgdk::GetVehiclePos(ompgdk::GetPlayerVehicleID(player.playerId), &position[0], &position[1], &position[2]);
	}
	else
	{
		ompgdk::GetPlayerPos(player.playerId, &position[0], &position[1], &position[2]);
	}
	// The SA-MP client parks a spectator's camera at (50, 50, 50) whenever it drops the spectate target
	// (target dead, streamed out, or not yet synced) and reports that as the player's position.
	if (ompgdk::GetPlayerState(player.playerId) == PlayerState::PlayerState_Spectating && position == Eigen::Vector3f(50.0f, 50.0f, 50.0f))
	{
		return false;
	}
	player.position = position;
	return true;
}

std::size_t Utility::getChunkTickRate(int type, int playerid)
{
	if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
	{
		std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
		if (p != core->getData()->players.end())
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					return p->second.chunkTickRate[STREAMER_TYPE_OBJECT];
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					return p->second.chunkTickRate[STREAMER_TYPE_MAP_ICON];
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					return p->second.chunkTickRate[STREAMER_TYPE_3D_TEXT_LABEL];
				}
			}
		}
	}
	return core->getData()->getGlobalChunkTickRate(type);
}

bool Utility::setChunkTickRate(int type, std::size_t value, int playerid)
{
	if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
	{
		std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
		if (p != core->getData()->players.end())
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					p->second.chunkTickRate[STREAMER_TYPE_OBJECT] = value;
					return true;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					p->second.chunkTickRate[STREAMER_TYPE_MAP_ICON] = value;
					return true;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					p->second.chunkTickRate[STREAMER_TYPE_3D_TEXT_LABEL] = value;
					return true;
				}
			}
		}
	}
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		switch (type)
		{
			case STREAMER_TYPE_OBJECT:
			{
				p->second.chunkTickRate[STREAMER_TYPE_OBJECT] = value;
				break;
			}
			case STREAMER_TYPE_MAP_ICON:
			{
				p->second.chunkTickRate[STREAMER_TYPE_MAP_ICON] = value;
				break;
			}
			case STREAMER_TYPE_3D_TEXT_LABEL:
			{
				p->second.chunkTickRate[STREAMER_TYPE_3D_TEXT_LABEL] = value;
				break;
			}
		}
	}
	return core->getData()->setGlobalChunkTickRate(type, value);
}

std::size_t Utility::getMaxVisibleItems(int type, int playerid)
{
	if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
	{
		std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
		if (p != core->getData()->players.end())
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					return p->second.maxVisibleObjects;
				}
				case STREAMER_TYPE_PICKUP:
				{
					return p->second.maxVisiblePickups;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					return p->second.maxVisibleMapIcons;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					return p->second.maxVisibleTextLabels;
				}
			}
		}
	}
	return core->getData()->getGlobalMaxVisibleItems(type);
}

bool Utility::setMaxVisibleItems(int type, std::size_t value, int playerid)
{
	if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
	{
		std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
		if (p != core->getData()->players.end())
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					p->second.maxVisibleObjects = value;
					return true;
				}
				case STREAMER_TYPE_PICKUP:
				{
					p->second.maxVisiblePickups = value;
					return true;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					p->second.maxVisibleMapIcons = value;
					return true;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					p->second.maxVisibleTextLabels = value;
					return true;
				}
			}
		}
	}
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		switch (type)
		{
			case STREAMER_TYPE_OBJECT:
			{
				p->second.maxVisibleObjects = value;
				break;
			}
			case STREAMER_TYPE_PICKUP:
			{
				p->second.maxVisiblePickups = value;
				break;
			}
			case STREAMER_TYPE_MAP_ICON:
			{
				p->second.maxVisibleMapIcons = value;
				break;
			}
			case STREAMER_TYPE_3D_TEXT_LABEL:
			{
				p->second.maxVisibleTextLabels = value;
				break;
			}
		}
	}
	return core->getData()->setGlobalMaxVisibleItems(type, value);
}

float Utility::getRadiusMultiplier(int type, int playerid)
{
	if (type >= 0 && type < STREAMER_MAX_TYPES)
	{
		if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
		{
			std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
			if (p != core->getData()->players.end())
			{
				return p->second.radiusMultipliers[type];
			}
		}
	}
	return core->getData()->getGlobalRadiusMultiplier(type);
}

bool Utility::setRadiusMultiplier(int type, float value, int playerid)
{
	if (type >= 0 && type < STREAMER_MAX_TYPES)
	{
		if (playerid >= 0 && playerid < PLAYER_POOL_SIZE)
		{
			std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerid);
			if (p != core->getData()->players.end())
			{
				p->second.radiusMultipliers[type] = value;
				return true;
			}
		}
		for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
		{
			p->second.radiusMultipliers[type] = value;
		}
	}
	return core->getData()->setGlobalRadiusMultiplier(type, value);
}

void Utility::processPendingDestroyedActors()
{
	std::vector<int> destroyedActors;
	destroyedActors.swap(core->getData()->destroyedActors);
	for (std::vector<int>::const_iterator a = destroyedActors.begin(); a != destroyedActors.end(); ++a)
	{
		if (ompgdk::IsValidActor(*a))
		{
			ompgdk::DestroyActor(*a);
		}
	}
}
