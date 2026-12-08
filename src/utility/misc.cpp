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
#include "../utility/item-lookup.h"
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

bool Utility::isPlanarArea(int type)
{
	return type != STREAMER_AREA_TYPE_SPHERE && type != STREAMER_AREA_TYPE_CUBOID;
}

static float getAreaMiddleHeight(const Item::Area &area)
{
	if (area.height[0] == -std::numeric_limits<float>::infinity() || area.height[1] == std::numeric_limits<float>::infinity())
	{
		return 0.0f;
	}
	return (area.height[0] + area.height[1]) / 2.0f;
}

Eigen::Vector3f Utility::getAreaCentre(const Item::Area &area, const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position)
{
	switch (area.type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		{
			const Eigen::Vector2f &centre = std::get<Eigen::Vector2f>(position);
			return Eigen::Vector3f(centre[0], centre[1], 0.0f);
		}
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			const Eigen::Vector2f &centre = std::get<Eigen::Vector2f>(position);
			return Eigen::Vector3f(centre[0], centre[1], getAreaMiddleHeight(area));
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			return std::get<Eigen::Vector3f>(position);
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			const Eigen::Vector2f centre = boost::geometry::return_centroid<Eigen::Vector2f>(std::get<Box2d>(position));
			return Eigen::Vector3f(centre[0], centre[1], 0.0f);
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			return boost::geometry::return_centroid<Eigen::Vector3f>(std::get<Box3d>(position));
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			const Eigen::Vector2f centre = boost::geometry::return_centroid<Eigen::Vector2f>(std::get<Polygon2d>(position));
			return Eigen::Vector3f(centre[0], centre[1], getAreaMiddleHeight(area));
		}
	}
	return Eigen::Vector3f::Zero();
}

template<typename F>
static void sendToObjectViewers(const Item::Object &object, bool rotation, F send)
{
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		std::unordered_map<int, int>::iterator i = p->second.internalObjects.find(object.objectId);
		if (i != p->second.internalObjects.end())
		{
			if (object.unreliableUpdates)
			{
				core->getUnreliableUpdates()->begin(p->first);
			}
			send(p->first, i->second);
			if (object.unreliableUpdates)
			{
				core->getUnreliableUpdates()->finish(p->second, object.objectId, rotation);
			}
		}
	}
}

void Utility::setTextLabelAttachment(const Item::SharedTextLabel &textLabel, int player, int vehicle)
{
	if (player == INVALID_PLAYER_ID && vehicle == INVALID_VEHICLE_ID)
	{
		return;
	}
	textLabel->attach = std::make_shared<Item::TextLabel::Attach>();
	textLabel->attach->player = player;
	textLabel->attach->vehicle = vehicle;
	if (textLabel->position.cwiseAbs().maxCoeff() > 50.0f)
	{
		textLabel->position.setZero();
	}
	core->getStreamer()->attachedTextLabels.insert(textLabel);
}

void Utility::updateAreaSize(Item::Area &area)
{
	switch (area.type)
	{
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			Box2d &box = std::get<Box2d>(area.position);
			boost::geometry::correct(box);
			area.comparableSize = static_cast<float>(boost::geometry::comparable_distance(box.min_corner(), box.max_corner()));
			area.size = static_cast<float>(boost::geometry::distance(box.min_corner(), box.max_corner()));
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			Box3d &box = std::get<Box3d>(area.position);
			boost::geometry::correct(box);
			const Eigen::Vector2f min(box.min_corner()[0], box.min_corner()[1]);
			const Eigen::Vector2f max(box.max_corner()[0], box.max_corner()[1]);
			area.comparableSize = static_cast<float>(boost::geometry::comparable_distance(min, max));
			area.size = static_cast<float>(boost::geometry::distance(min, max));
			break;
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			const Box2d box = boost::geometry::return_envelope<Box2d>(std::get<Polygon2d>(area.position));
			area.comparableSize = static_cast<float>(boost::geometry::comparable_distance(box.min_corner(), box.max_corner()));
			area.size = static_cast<float>(boost::geometry::distance(box.min_corner(), box.max_corner()));
			break;
		}
	}
}

void Utility::sendTextLabelText(const Item::SharedTextLabel &textLabel)
{
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		std::unordered_map<int, int>::iterator i = p->second.internalTextLabels.find(textLabel->textLabelId);
		if (i != p->second.internalTextLabels.end())
		{
			ompgdk::UpdatePlayer3DTextLabelText(p->first, i->second, textLabel->color, getTextLabelTextForLanguage(textLabel, p->second.language).c_str());
		}
	}
}

void Utility::sendObjectPosition(const Item::Object &object)
{
	sendToObjectViewers(object, false, [&](int playerId, int internalId)
	{
		ompgdk::SetPlayerObjectPos(playerId, internalId, object.position[0], object.position[1], object.position[2]);
	});
}

void Utility::sendObjectRotation(const Item::Object &object)
{
	sendToObjectViewers(object, true, [&](int playerId, int internalId)
	{
		ompgdk::SetPlayerObjectRot(playerId, internalId, object.rotation[0], object.rotation[1], object.rotation[2]);
	});
}

template<typename F>
static void forEachInternalActor(const Item::Actor &actor, F callback)
{
	for (std::unordered_set<int>::const_iterator w = actor.worlds.begin(); w != actor.worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(actor.actorId, *w));
		if (i != core->getData()->internalActors.end())
		{
			callback(i->second);
		}
	}
}

void Utility::sendInternalActorsPosition(const Item::Actor &actor)
{
	forEachInternalActor(actor, [&](int internalId)
	{
		ompgdk::SetActorPos(internalId, actor.position[0], actor.position[1], actor.position[2]);
	});
}

void Utility::sendInternalActorsHealth(const Item::Actor &actor)
{
	forEachInternalActor(actor, [&](int internalId)
	{
		ompgdk::SetActorHealth(internalId, actor.health);
	});
}

void Utility::extendAttachedObjectStreamDistance(Item::Object &object)
{
	const Item::SharedObject &parent = Utility::findItem<STREAMER_TYPE_OBJECT>(object.attach->object);
	if (!parent)
	{
		return;
	}
	if (object.comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF && parent->comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF)
	{
		if (object.originalComparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
		{
			object.originalComparableStreamDistance = object.comparableStreamDistance;
		}
		object.comparableStreamDistance = parent->comparableStreamDistance + static_cast<float>(boost::geometry::comparable_distance(object.position, parent->position));
	}
}

void Utility::restoreObjectStreamDistance(Item::Object &object)
{
	if (object.originalComparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF && object.comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF)
	{
		object.comparableStreamDistance = object.originalComparableStreamDistance;
		object.originalComparableStreamDistance = -1.0f;
	}
}

void Utility::setObjectPosition(const Item::SharedObject &object, const Eigen::Vector3f &position)
{
	const Eigen::Vector3f previousPosition = object->position;
	object->position = position;
	sendObjectPosition(*object);
	if (previousPosition[0] != object->position[0] || previousPosition[1] != object->position[1])
	{
		if (object->cell)
		{
			core->getGrid()->removeObject(object, true);
		}
	}
	if (object->move)
	{
		object->move->duration = static_cast<int>((static_cast<float>(boost::geometry::distance(std::get<0>(object->move->position), object->position) / object->move->speed) * 1000.0f));
		std::get<1>(object->move->position) = object->position;
		std::get<2>(object->move->position) = (std::get<0>(object->move->position) - object->position) / static_cast<float>(object->move->duration);
		if ((std::get<0>(object->move->rotation).maxCoeff() + 1000.0f) > std::numeric_limits<float>::epsilon())
		{
			std::get<1>(object->move->rotation) = object->rotation;
			std::get<2>(object->move->rotation) = (std::get<0>(object->move->rotation) - object->rotation) / static_cast<float>(object->move->duration);
		}
		object->move->time = std::chrono::steady_clock::now();
	}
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

void Utility::sendPlayerMaterialText(int playerId, int internalId, int index, const Item::Object::Material::Text &text, const std::string &value)
{
	ompgdk::SetPlayerObjectMaterialText(playerId, internalId, value.c_str(), index, text.materialSize, text.fontFace.c_str(), text.fontSize, text.bold, text.fontColor, text.backColor, text.textAlignment);
}

void Utility::sendObjectMaterialText(const Item::Object &object, int index)
{
	const std::shared_ptr<Item::Object::Material::Text> &text = object.materials.at(index).text;
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		std::unordered_map<int, int>::iterator i = p->second.internalObjects.find(object.objectId);
		if (i != p->second.internalObjects.end())
		{
			sendPlayerMaterialText(p->first, i->second, index, *text, getMaterialTextForLanguage(text, p->second.language));
		}
	}
}

void Utility::sendObjectMaterialLanguageText(const Item::Object &object, int index, int language)
{
	const std::shared_ptr<Item::Object::Material::Text> &text = object.materials.at(index).text;
	const std::string &value = getMaterialTextForLanguage(text, language);
	forEachPlayerWithLanguage(&Player::internalObjects, object.objectId, language, [&](Player &player, int internalId)
	{
		sendPlayerMaterialText(player.playerId, internalId, index, *text, value);
	});
}

void Utility::sendTextLabelLanguageText(const Item::SharedTextLabel &textLabel, int language)
{
	const std::string &value = getTextLabelTextForLanguage(textLabel, language);
	forEachPlayerWithLanguage(&Player::internalTextLabels, textLabel->textLabelId, language, [&](Player &player, int internalId)
	{
		ompgdk::UpdatePlayer3DTextLabelText(player.playerId, internalId, textLabel->color, value.c_str());
	});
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
		Player *p = Utility::findPlayer(playerid);
		if (p)
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					return p->chunkTickRate[STREAMER_TYPE_OBJECT];
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					return p->chunkTickRate[STREAMER_TYPE_MAP_ICON];
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					return p->chunkTickRate[STREAMER_TYPE_3D_TEXT_LABEL];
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
		Player *p = Utility::findPlayer(playerid);
		if (p)
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					p->chunkTickRate[STREAMER_TYPE_OBJECT] = value;
					return true;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					p->chunkTickRate[STREAMER_TYPE_MAP_ICON] = value;
					return true;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					p->chunkTickRate[STREAMER_TYPE_3D_TEXT_LABEL] = value;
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
		Player *p = Utility::findPlayer(playerid);
		if (p)
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					return p->maxVisibleObjects;
				}
				case STREAMER_TYPE_PICKUP:
				{
					return p->maxVisiblePickups;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					return p->maxVisibleMapIcons;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					return p->maxVisibleTextLabels;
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
		Player *p = Utility::findPlayer(playerid);
		if (p)
		{
			switch (type)
			{
				case STREAMER_TYPE_OBJECT:
				{
					p->maxVisibleObjects = value;
					return true;
				}
				case STREAMER_TYPE_PICKUP:
				{
					p->maxVisiblePickups = value;
					return true;
				}
				case STREAMER_TYPE_MAP_ICON:
				{
					p->maxVisibleMapIcons = value;
					return true;
				}
				case STREAMER_TYPE_3D_TEXT_LABEL:
				{
					p->maxVisibleTextLabels = value;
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
			Player *p = Utility::findPlayer(playerid);
			if (p)
			{
				return p->radiusMultipliers[type];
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
			Player *p = Utility::findPlayer(playerid);
			if (p)
			{
				p->radiusMultipliers[type] = value;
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
