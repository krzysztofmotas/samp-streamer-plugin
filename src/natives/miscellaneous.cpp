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
#include "../natives.h"
#include "../core.h"
#include "../utility/item-lookup.h"
#include "../streaming/item-traits.h"
#include "../utility.h"

cell AMX_NATIVE_CALL Natives::Streamer_GetDistanceToItem(AMX *amx, cell *params)
{
	CHECK_PARAMS(7);
	int dimensions = static_cast<int>(params[7]);
	Eigen::Vector3f position = Eigen::Vector3f::Zero();
	switch (static_cast<int>(params[4]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[5]));
			if (o)
			{
				if (o->attach)
				{
					position = o->attach->position;
				}
				else
				{
					position = o->position;
				}
				break;
			}
			return 0;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[5]));
			if (!p)
			{
				return 0;
			}
			position = p->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[5]));
			if (!c)
			{
				return 0;
			}
			position = c->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[5]));
			if (!r)
			{
				return 0;
			}
			position = r->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[5]));
			if (!m)
			{
				return 0;
			}
			position = m->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[5]));
			if (t)
			{
				if (t->attach)
				{
					position = t->attach->position;
				}
				else
				{
					position = t->position;
				}
				break;
			}
			return 0;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[5]));
			if (!a)
			{
				return 0;
			}
			position = Utility::getAreaCentre(*a, a->attach ? a->attach->position : a->position);
			if (Utility::isPlanarArea(a->type))
			{
				float distance = static_cast<float>(boost::geometry::distance(Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2])), Eigen::Vector2f(position[0], position[1])));
				Utility::storeFloatInNative(amx, params[6], distance);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[5]));
			if (!a)
			{
				return 0;
			}
			position = a->position;
			break;
			return 0;
		}
		default:
		{
			Utility::logError("Streamer_GetDistanceToItem: Invalid type specified.");
			return 0;
		}
	}
	switch (dimensions)
	{
		case 2:
		{
			float distance = static_cast<float>(boost::geometry::distance(Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2])), Eigen::Vector2f(position[0], position[1])));
			Utility::storeFloatInNative(amx, params[6], distance);
			return 1;
		}
		case 3:
		{
			float distance = static_cast<float>(boost::geometry::distance(Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3])), position));
			Utility::storeFloatInNative(amx, params[6], distance);
			return 1;
		}
		default:
		{
			Utility::logError("Streamer_GetDistanceToItem: Invalid number of dimensions specified (outside range of 2-3).");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetDistanceToAreaBoundary(AMX *amx, cell *params)
{
	CHECK_PARAMS(6);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[4]));
	if (!a)
	{
		return 0;
	}
	const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &areaPosition = a->attach ? a->attach->position : a->position;
	const Eigen::Vector2f &height = a->attach ? a->attach->height : a->height;
	Eigen::Vector2f point2d(amx_ctof(params[1]), amx_ctof(params[2]));
	float z = amx_ctof(params[3]);
	float distance = 0.0f;
	switch (a->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		{
			float planarDistance = static_cast<float>(boost::geometry::distance(point2d, std::get<Eigen::Vector2f>(areaPosition)));
			distance = std::max(planarDistance - a->size, 0.0f);
			break;
		}
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			float planarDistance = std::max(static_cast<float>(boost::geometry::distance(point2d, std::get<Eigen::Vector2f>(areaPosition))) - a->size, 0.0f);
			switch (static_cast<int>(params[6]))
			{
				case 2:
				{
					distance = planarDistance;
					break;
				}
				case 3:
				{
					float verticalDistance = Utility::getVerticalDistanceToRange(z, height);
					distance = std::sqrt(planarDistance * planarDistance + verticalDistance * verticalDistance);
					break;
				}
				default:
				{
					Utility::logError("Streamer_GetDistanceToAreaBoundary: Invalid number of dimensions specified (outside range of 2-3).");
					return 0;
				}
			}
			break;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			float centerDistance = 0.0f;
			switch (static_cast<int>(params[6]))
			{
				case 2:
				{
					Eigen::Vector3f center = std::get<Eigen::Vector3f>(areaPosition);
					centerDistance = static_cast<float>(boost::geometry::distance(point2d, Eigen::Vector2f(center[0], center[1])));
					break;
				}
				case 3:
				{
					centerDistance = static_cast<float>(boost::geometry::distance(Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3])), std::get<Eigen::Vector3f>(areaPosition)));
					break;
				}
				default:
				{
					Utility::logError("Streamer_GetDistanceToAreaBoundary: Invalid number of dimensions specified (outside range of 2-3).");
					return 0;
				}
			}
			distance = std::max(centerDistance - a->size, 0.0f);
			break;
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			distance = static_cast<float>(boost::geometry::distance(point2d, std::get<Box2d>(areaPosition)));
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			switch (static_cast<int>(params[6]))
			{
				case 2:
				{
					Box3d box3d = std::get<Box3d>(areaPosition);
					Box2d box2d(Eigen::Vector2f(box3d.min_corner()[0], box3d.min_corner()[1]), Eigen::Vector2f(box3d.max_corner()[0], box3d.max_corner()[1]));
					distance = static_cast<float>(boost::geometry::distance(point2d, box2d));
					break;
				}
				case 3:
				{
					distance = static_cast<float>(boost::geometry::distance(Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3])), std::get<Box3d>(areaPosition)));
					break;
				}
				default:
				{
					Utility::logError("Streamer_GetDistanceToAreaBoundary: Invalid number of dimensions specified (outside range of 2-3).");
					return 0;
				}
			}
			break;
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			float planarDistance = static_cast<float>(boost::geometry::distance(point2d, std::get<Polygon2d>(areaPosition)));
			switch (static_cast<int>(params[6]))
			{
				case 2:
				{
					distance = planarDistance;
					break;
				}
				case 3:
				{
					float verticalDistance = Utility::getVerticalDistanceToRange(z, height);
					distance = std::sqrt(planarDistance * planarDistance + verticalDistance * verticalDistance);
					break;
				}
				default:
				{
					Utility::logError("Streamer_GetDistanceToAreaBoundary: Invalid number of dimensions specified (outside range of 2-3).");
					return 0;
				}
			}
			break;
		}
		default:
		{
			return 0;
		}
	}
	Utility::storeFloatInNative(amx, params[5], distance);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleItem(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[2]), static_cast<int>(params[3]));
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withAnyItem(static_cast<int>(params[2]), static_cast<int>(params[3]), [&](auto &item)
	{
		if (!static_cast<int>(params[4]))
		{
			result = static_cast<cell>(Utility::removeFromContainer(item->players, static_cast<int>(params[1])));
		}
		else
		{
			result = static_cast<cell>(Utility::addToContainer(item->players, static_cast<int>(params[1])));
		}
	});
	return Utility::finishItemLookup(lookup, "Streamer_ToggleItem", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleItem(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withAnyItem(static_cast<int>(params[2]), static_cast<int>(params[3]), [&](auto &item)
	{
		result = static_cast<cell>(Utility::isInContainer(item->players, static_cast<int>(params[1])));
	});
	return Utility::finishItemLookup(lookup, "Streamer_IsToggleItem", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleAllItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[2]));
	std::unordered_set<int> exceptions;
	Utility::convertArrayToContainer(amx, params[4], params[5], exceptions);
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			for (std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.begin(); o != core->getData()->objects.end(); ++o)
			{
				std::unordered_set<int>::iterator e = exceptions.find(o->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(o->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(o->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_PICKUP:
		{
			for (std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.begin(); p != core->getData()->pickups.end(); ++p)
			{
				std::unordered_set<int>::iterator e = exceptions.find(p->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(p->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(p->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_CP:
		{
			for (std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.begin(); c != core->getData()->checkpoints.end(); ++c)
			{
				std::unordered_set<int>::iterator e = exceptions.find(c->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(c->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(c->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			for (std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.begin(); r != core->getData()->raceCheckpoints.end(); ++r)
			{
				std::unordered_set<int>::iterator e = exceptions.find(r->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(r->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(r->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			for (std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.begin(); m != core->getData()->mapIcons.end(); ++m)
			{
				std::unordered_set<int>::iterator e = exceptions.find(m->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(m->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(m->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			for (std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.begin(); t != core->getData()->textLabels.end(); ++t)
			{
				std::unordered_set<int>::iterator e = exceptions.find(t->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(t->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(t->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_AREA:
		{
			for (std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
			{
				std::unordered_set<int>::iterator e = exceptions.find(a->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(a->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(a->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		case STREAMER_TYPE_ACTOR:
		{
			for (std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.begin(); a != core->getData()->actors.end(); ++a)
			{
				std::unordered_set<int>::iterator e = exceptions.find(a->first);
				if (e == exceptions.end())
				{
					if (!static_cast<int>(params[3]))
					{
						Utility::removeFromContainer(a->second->players, static_cast<int>(params[1]));
					}
					else
					{
						Utility::addToContainer(a->second->players, static_cast<int>(params[1]));
					}
				}
			}
			return 1;
		}
		default:
		{
			Utility::logError("Streamer_ToggleAllItems: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetItemInternalID(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_ACTOR:
		{
			Player *p = Utility::findPlayer(static_cast<int>(params[1]));
			if (!p || core->getData()->actors.find(static_cast<int>(params[3])) == core->getData()->actors.end())
			{
				return INVALID_ACTOR_ID;
			}
			const int internalId = Utility::findPlayerInternalActor(static_cast<int>(params[3]), *p);
			return static_cast<cell>(internalId);
		}
	}
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return -1;
	}
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, int>::iterator i = p->internalObjects.find(static_cast<int>(params[3]));
			if (i != p->internalObjects.end())
			{
				return static_cast<cell>(i->second);
			}
			return INVALID_OBJECT_ID;
		}
		case STREAMER_TYPE_CP:
		{
			if (p->visibleCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return -1;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (p->visibleRaceCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return -1;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, int>::iterator i = p->internalPickups.find(static_cast<int>(params[3]));
			if (i != p->internalPickups.end())
			{
				return static_cast<cell>(i->second);
			}
			return INVALID_PICKUP_ID;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, int>::iterator i = p->internalMapIcons.find(static_cast<int>(params[3]));
			if (i != p->internalMapIcons.end())
			{
				return static_cast<cell>(i->second);
			}
			return -1;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, int>::iterator i = p->internalTextLabels.find(static_cast<int>(params[3]));
			if (i != p->internalTextLabels.end())
			{
				return static_cast<cell>(i->second);
			}
			return INVALID_TEXT_LABEL_ID;
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_set<int>::iterator i = p->internalAreas.find(static_cast<int>(params[3]));
			if (i != p->internalAreas.end())
			{
				return *i;
			}
			return INVALID_STREAMER_ID;
		}
		default:
		{
			Utility::logError("Streamer_GetItemInternalID: Invalid type specified.");
			return -1;
		}
	}
	return -1;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetItemStreamerID(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_ACTOR:
		{
			for (std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin(); i != core->getData()->internalActors.end(); ++i)
			{
				if (i->second == static_cast<int>(params[3]))
				{
					return i->first.first;
				}
			}
			return INVALID_STREAMER_ID;
		}
	}
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return INVALID_STREAMER_ID;
	}
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, int>::iterator r = p->internalObjectsReverse.find(static_cast<int>(params[3]));
			if (r != p->internalObjectsReverse.end())
			{
				return r->second;
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_CP:
		{
			if (p->visibleCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (p->visibleRaceCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, int>::iterator i = p->internalPickupsReverse.find(static_cast<int>(params[3]));
			if (i != p->internalPickupsReverse.end())
			{
				return i->second;
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			for (std::unordered_map<int, int>::iterator i = p->internalMapIcons.begin(); i != p->internalMapIcons.end(); ++i)
			{
				if (i->second == static_cast<int>(params[3]))
				{
					return i->first;
				}
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			for (std::unordered_map<int, int>::iterator i = p->internalTextLabels.begin(); i != p->internalTextLabels.end(); ++i)
			{
				if (i->second == static_cast<int>(params[3]))
				{
					return i->first;
				}
			}
			return INVALID_STREAMER_ID;
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_set<int>::iterator i = p->internalAreas.find(static_cast<int>(params[3]));
			if (i != p->internalAreas.end())
			{
				return *i;
			}
			return INVALID_STREAMER_ID;
		}
		default:
		{
			Utility::logError("Streamer_GetItemStreamerID: Invalid type specified.");
			return INVALID_STREAMER_ID;
		}
	}
	return INVALID_STREAMER_ID;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsItemVisible(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_ACTOR:
		{
			Player *p = Utility::findPlayer(static_cast<int>(params[1]));
			if (!p || core->getData()->actors.find(static_cast<int>(params[3])) == core->getData()->actors.end())
			{
				return 0;
			}
			const int internalId = Utility::findPlayerInternalActor(static_cast<int>(params[3]), *p);
			return static_cast<cell>(internalId != INVALID_ACTOR_ID);
		}
	}
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, int>::iterator i = p->internalObjects.find(static_cast<int>(params[3]));
			if (i != p->internalObjects.end())
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_CP:
		{
			if (p->visibleCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (p->visibleRaceCheckpoint == static_cast<int>(params[3]))
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, int>::iterator i = p->internalPickups.find(static_cast<int>(params[3]));
			if (i != p->internalPickups.end())
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, int>::iterator i = p->internalMapIcons.find(static_cast<int>(params[3]));
			if (i != p->internalMapIcons.end())
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, int>::iterator i = p->internalTextLabels.find(static_cast<int>(params[3]));
			if (i != p->internalTextLabels.end())
			{
				return 1;
			}
			return 0;
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_set<int>::iterator i = p->internalAreas.find(static_cast<int>(params[3]));
			if (i != p->internalAreas.end())
			{
				return 1;
			}
			return 0;
		}
		default:
		{
			Utility::logError("Streamer_IsItemVisible: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_DestroyAllVisibleItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	bool serverWide = static_cast<int>(params[3]) != 0;
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_ACTOR:
		{
			std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin();
			while (i != core->getData()->internalActors.end())
			{
				const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(i->first.first);
				if (serverWide || (a && a->amx == amx))
				{
					ompgdk::DestroyActor(i->second);
					i = core->getData()->internalActors.erase(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
	}
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, int>::iterator i = p->internalObjects.begin();
			while (i != p->internalObjects.end())
			{
				const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(i->first);
				if (serverWide || (o && o->amx == amx))
				{
					ompgdk::DestroyPlayerObject(p->playerId, i->second);
					i = p->eraseInternalObject(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_CP:
		{
			if (p->visibleCheckpoint)
			{
				const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(p->visibleCheckpoint);
				if (serverWide || (c && c->amx == amx))
				{
					ompgdk::DisablePlayerCheckpoint(p->playerId);
					p->activeCheckpoint = 0;
					p->visibleCheckpoint = 0;
					return 1;
				}
			}
			return 0;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (p->visibleRaceCheckpoint)
			{
				const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(p->visibleRaceCheckpoint);
				if (serverWide || (r && r->amx == amx))
				{
					ompgdk::DisablePlayerRaceCheckpoint(p->playerId);
					p->activeRaceCheckpoint = 0;
					p->visibleRaceCheckpoint = 0;
					return 1;
				}
			}
			return 0;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, int>::iterator i = p->internalPickups.begin();
			while (i != p->internalPickups.end())
			{
				const Item::SharedPickup &q = Utility::findItem<STREAMER_TYPE_PICKUP>(i->first);
				if (serverWide || (q && q->amx == amx))
				{
					ompgdk::DestroyPlayerPickup(p->playerId, i->second);
					i = p->eraseInternalPickup(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, int>::iterator i = p->internalMapIcons.begin();
			while (i != p->internalMapIcons.end())
			{
				const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(i->first);
				if (serverWide || (m && m->amx == amx))
				{
					ompgdk::RemovePlayerMapIcon(p->playerId, i->second);
					p->mapIconIdentifier.remove(i->second, p->internalMapIcons.size());
					i = p->eraseInternalMapIcon(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, int>::iterator i = p->internalTextLabels.begin();
			while (i != p->internalTextLabels.end())
			{
				const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(i->first);
				if (serverWide || (t && t->amx == amx))
				{
					ompgdk::DeletePlayer3DTextLabel(p->playerId, i->second);
					i = p->eraseInternalTextLabel(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_set<int>::iterator i = p->internalAreas.begin();
			while (i != p->internalAreas.end())
			{
				const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(*i);
				if (serverWide || (a && a->amx == amx))
				{
					i = p->internalAreas.erase(i);
				}
				else
				{
					++i;
				}
			}
			return 1;
		}
		default:
		{
			Utility::logError("Streamer_DestroyAllVisibleItems: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_CountVisibleItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	bool serverWide = static_cast<int>(params[3]) != 0;
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_ACTOR:
		{
			return static_cast<cell>(core->getData()->internalActors.size());
		}
	}
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	switch (static_cast<int>(params[2]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			if (serverWide)
			{
				return static_cast<cell>(p->internalObjects.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, int>::iterator i = p->internalObjects.begin(); i != p->internalObjects.end(); ++i)
				{
					const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(i->first);
					if (o && o->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_PICKUP:
		{
			if (serverWide)
			{
				return static_cast<cell>(p->internalPickups.size());
			}
			int count = 0;
			for (std::unordered_map<int, int>::iterator i = p->internalPickups.begin(); i != p->internalPickups.end(); ++i)
			{
				const Item::SharedPickup &q = Utility::findItem<STREAMER_TYPE_PICKUP>(i->first);
				if (q && q->amx == amx)
				{
					++count;
				}
			}
			return static_cast<cell>(count);
		}
		case STREAMER_TYPE_CP:
		{
			if (p->visibleCheckpoint)
			{
				const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(p->visibleCheckpoint);
				if (serverWide || (c && c->amx == amx))
				{
					return 1;
				}
			}
			return 0;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (p->visibleRaceCheckpoint)
			{
				const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(p->visibleRaceCheckpoint);
				if (serverWide || (r && r->amx == amx))
				{
					return 1;
				}
			}
			return 0;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			if (serverWide)
			{
				return static_cast<cell>(p->internalMapIcons.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, int>::iterator i = p->internalMapIcons.begin(); i != p->internalMapIcons.end(); ++i)
				{
					const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(i->first);
					if (m && m->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			if (serverWide)
			{
				return static_cast<cell>(p->internalTextLabels.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, int>::iterator i = p->internalTextLabels.begin(); i != p->internalTextLabels.end(); ++i)
				{
					const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(i->first);
					if (t && t->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_AREA:
		{
			if (serverWide)
			{
				return static_cast<cell>(p->internalAreas.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_set<int>::iterator i = p->internalAreas.begin(); i != p->internalAreas.end(); ++i)
				{
					const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(*i);
					if (a && a->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		default:
		{
			Utility::logError("Streamer_CountVisibleItems: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_DestroyAllItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	bool serverWide = static_cast<int>(params[2]) != 0;
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.begin();
			while (o != core->getData()->objects.end())
			{
				if (serverWide || o->second->amx == amx)
				{
					o = Utility::destroyObject(o);
				}
				else
				{
					++o;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.begin();
			while (p != core->getData()->pickups.end())
			{
				if (serverWide || p->second->amx == amx)
				{
					p = Utility::destroyPickup(p);
				}
				else
				{
					++p;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_CP:
		{
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.begin();
			while (c != core->getData()->checkpoints.end())
			{
				if (serverWide || c->second->amx == amx)
				{
					c = Utility::destroyCheckpoint(c);
				}
				else
				{
					++c;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.begin();
			while (r != core->getData()->raceCheckpoints.end())
			{
				if (serverWide || r->second->amx == amx)
				{
					r = Utility::destroyRaceCheckpoint(r);
				}
				else
				{
					++r;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.begin();
			while (m != core->getData()->mapIcons.end())
			{
				if (serverWide || m->second->amx == amx)
				{
					m = Utility::destroyMapIcon(m);
				}
				else
				{
					++m;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.begin();
			while (t != core->getData()->textLabels.end())
			{
				if (serverWide || t->second->amx == amx)
				{
					t = Utility::destroyTextLabel(t);
				}
				else
				{
					++t;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_AREA:
		{
			Utility::executeFinalAreaCallbacksForAllAreas(amx, serverWide);
			std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.begin();
			while (a != core->getData()->areas.end())
			{
				if (serverWide || a->second->amx == amx)
				{
					a = Utility::destroyArea(a);
				}
				else
				{
					++a;
				}
			}
			return 1;
		}
		case STREAMER_TYPE_ACTOR:
		{
			std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.begin();
			while (a != core->getData()->actors.end())
			{
				if (serverWide || a->second->amx == amx)
				{
					a = Utility::destroyActor(a);
				}
				else
				{
					++a;
				}
			}
			return 1;
		}
		default:
		{
			Utility::logError("Streamer_DestroyAllItems: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_CountItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	bool serverWide = static_cast<int>(params[2]) != 0;
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->objects.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.begin(); o != core->getData()->objects.end(); ++o)
				{
					if (o->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_PICKUP:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->pickups.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.begin(); p != core->getData()->pickups.end(); ++p)
				{
					if (p->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_CP:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->checkpoints.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.begin(); c != core->getData()->checkpoints.end(); ++c)
				{
					if (c->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_RACE_CP:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->raceCheckpoints.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.begin(); r != core->getData()->raceCheckpoints.end(); ++r)
				{
					if (r->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->mapIcons.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.begin(); m != core->getData()->mapIcons.end(); ++m)
				{
					if (m->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->textLabels.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.begin(); t != core->getData()->textLabels.end(); ++t)
				{
					if (t->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_AREA:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->areas.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
				{
					if (a->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		case STREAMER_TYPE_ACTOR:
		{
			if (serverWide)
			{
				return static_cast<cell>(core->getData()->actors.size());
			}
			else
			{
				int count = 0;
				for (std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.begin(); a != core->getData()->actors.end(); ++a)
				{
					if (a->second->amx == amx)
					{
						++count;
					}
				}
				return static_cast<cell>(count);
			}
		}
		default:
		{
			Utility::logError("Streamer_CountItems: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetNearbyItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	Eigen::Vector2f position2d = Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2]));
	Eigen::Vector3f position3d = Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]));
	float range = amx_ctof(params[7]) * amx_ctof(params[7]);
	int worldId = static_cast<int>(params[8]);
	std::multimap<float, int> orderedItems;
	std::vector<SharedCell> pointCells;
	core->getGrid()->findMinimalCellsForPoint(position2d, pointCells, range);
	switch (static_cast<int>(params[4]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedObject>::const_iterator o = (*p)->objects.get().begin(); o != (*p)->objects.get().end(); ++o)
				{
					if (Utility::isItemInWorld((*o)->worlds, worldId))
					{
						float distance = 0.0f;
						if ((*o)->attach)
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*o)->attach->position));
						}
						else
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*o)->position));
						}
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*o)->objectId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedPickup>::const_iterator q = (*p)->pickups.get().begin(); q != (*p)->pickups.get().end(); ++q)
				{
					if (Utility::isItemInWorld((*q)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*q)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*q)->pickupId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedCheckpoint>::const_iterator c = (*p)->checkpoints.get().begin(); c != (*p)->checkpoints.get().end(); ++c)
				{
					if (Utility::isItemInWorld((*c)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*c)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*c)->checkpointId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedRaceCheckpoint>::const_iterator r = (*p)->raceCheckpoints.get().begin(); r != (*p)->raceCheckpoints.get().end(); ++r)
				{
					if (Utility::isItemInWorld((*r)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*r)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*r)->raceCheckpointId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedMapIcon>::const_iterator m = (*p)->mapIcons.get().begin(); m != (*p)->mapIcons.get().end(); ++m)
				{
					if (Utility::isItemInWorld((*m)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*m)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*m)->mapIconId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedTextLabel>::const_iterator t = (*p)->textLabels.get().begin(); t != (*p)->textLabels.get().end(); ++t)
				{
					if (Utility::isItemInWorld((*t)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*t)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*t)->textLabelId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedArea>::const_iterator a = (*p)->areas.get().begin(); a != (*p)->areas.get().end(); ++a)
				{
					if (Utility::isItemInWorld((*a)->worlds, worldId))
					{
						const Eigen::Vector3f centre = Utility::getAreaCentre(**a, (*a)->position);
						float distance = 0.0f;
						if (Utility::isPlanarArea((*a)->type))
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(position2d, Eigen::Vector2f(centre[0], centre[1])));
						}
						else
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(position3d, centre));
						}
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*a)->areaId));
						}
					}
				}
			}
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			for (std::vector<SharedCell>::const_iterator p = pointCells.begin(); p != pointCells.end(); ++p)
			{
				for (std::vector<Item::SharedActor>::const_iterator a = (*p)->actors.get().begin(); a != (*p)->actors.get().end(); ++a)
				{
					if (Utility::isItemInWorld((*a)->worlds, worldId))
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(position3d, (*a)->position));
						if (distance < range)
						{
							orderedItems.insert(std::pair<float, int>(distance, (*a)->actorId));
						}
					}
				}
			}
			break;
		}
		default:
		{
			Utility::logError("Streamer_GetNearbyItems: Invalid type specified.");
			return 0;
		}
	}
	std::vector<int> finalItems;
	for (std::multimap<float, int>::iterator i = orderedItems.begin(); i != orderedItems.end(); ++i)
	{
		finalItems.push_back(i->second);
	}
	Utility::convertContainerToArray(amx, params[5], params[6], finalItems);
	return static_cast<cell>(finalItems.size());
}

cell AMX_NATIVE_CALL Natives::Streamer_GetAllVisibleItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	std::multimap<float, int> orderedItems;
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (p)
	{
		switch (static_cast<int>(params[2]))
		{
			case STREAMER_TYPE_OBJECT:
			{
				for (std::unordered_map<int, int>::iterator i = p->internalObjects.begin(); i != p->internalObjects.end(); ++i)
				{
					const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(i->first);
					if (o)
					{
						float distance = 0.0f;
						if (o->attach)
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(p->position, o->attach->position));
						}
						else
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(p->position, o->position));
						}
						orderedItems.insert(std::pair<float, int>(distance, o->objectId));
					}
				}
				break;
			}
			case STREAMER_TYPE_PICKUP:
			{
				for (std::unordered_map<int, int>::iterator i = p->internalPickups.begin(); i != p->internalPickups.end(); ++i)
				{
					const Item::SharedPickup &q = Utility::findItem<STREAMER_TYPE_PICKUP>(i->first);
					if (q)
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(p->position, q->position));
						orderedItems.insert(std::pair<float, int>(distance, q->pickupId));
					}
				}
				break;
			}
			case STREAMER_TYPE_CP:
			{
				if (p->visibleCheckpoint != INVALID_STREAMER_ID)
				{
					const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(p->visibleCheckpoint);
					if (c)
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(p->position, c->position));
						orderedItems.insert(std::pair<float, int>(distance, c->checkpointId));
					}
				}
				break;
			}
			case STREAMER_TYPE_RACE_CP:
			{
				if (p->visibleRaceCheckpoint != INVALID_STREAMER_ID)
				{
					const Item::SharedRaceCheckpoint &c = Utility::findItem<STREAMER_TYPE_RACE_CP>(p->visibleRaceCheckpoint);
					if (c)
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(p->position, c->position));
						orderedItems.insert(std::pair<float, int>(distance, c->raceCheckpointId));
					}
				}
				break;
			}
			case STREAMER_TYPE_MAP_ICON:
			{
				for (std::unordered_map<int, int>::iterator i = p->internalMapIcons.begin(); i != p->internalMapIcons.end(); ++i)
				{
					const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(i->first);
					if (m)
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(p->position, m->position));
						orderedItems.insert(std::pair<float, int>(distance, m->mapIconId));
					}
				}
				break;
			}
			case STREAMER_TYPE_3D_TEXT_LABEL:
			{
				for (std::unordered_map<int, int>::iterator i = p->internalTextLabels.begin(); i != p->internalTextLabels.end(); ++i)
				{
					const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(i->first);
					if (t)
					{
						float distance = 0.0f;
						if (t->attach)
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(p->position, t->attach->position));
						}
						else
						{
							distance = static_cast<float>(boost::geometry::comparable_distance(p->position, t->position));
						}
						orderedItems.insert(std::pair<float, int>(distance, t->textLabelId));
					}
				}
				break;
			}
			case STREAMER_TYPE_ACTOR:
			{
				for (std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin(); i != core->getData()->internalActors.end(); ++i)
				{
					const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(i->first.first);
					if (a)
					{
						float distance = static_cast<float>(boost::geometry::comparable_distance(p->position, a->position));
						orderedItems.insert(std::pair<float, int>(distance, a->actorId));
					}
				}
				break;
			}
		}
	}
	std::vector<int> finalItems;
	for (std::multimap<float, int>::iterator i = orderedItems.begin(); i != orderedItems.end(); ++i)
	{
		finalItems.push_back(i->second);
	}
	Utility::convertContainerToArray(amx, params[3], params[4], finalItems);
	return static_cast<cell>(finalItems.size());
}

cell AMX_NATIVE_CALL Natives::Streamer_GetItemPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	Eigen::Vector3f position = Eigen::Vector3f::Zero();
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (o)
			{
				if (o->attach)
				{
					position = o->attach->position;
				}
				else
				{
					position = o->position;
				}
				break;
			}
			return 0;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (!p)
			{
				return 0;
			}
			position = p->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (!c)
			{
				return 0;
			}
			position = c->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (!r)
			{
				return 0;
			}
			position = r->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (!m)
			{
				return 0;
			}
			position = m->position;
			break;
			return 0;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (t)
			{
				if (t->attach)
				{
					position = t->attach->position;
				}
				else
				{
					position = t->position;
				}
				break;
			}
			return 0;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (!a)
			{
				return 0;
			}
			position = Utility::getAreaCentre(*a, a->attach ? a->attach->position : a->position);
			break;
			return 0;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (!a)
			{
				return 0;
			}
			position = a->position;
			break;
			return 0;
		}
		default:
		{
			Utility::logError("Streamer_GetItemPos: Invalid type specified.");
			return 0;
		}
	}
	Utility::storeFloatInNative(amx, params[3], position[0]);
	Utility::storeFloatInNative(amx, params[4], position[1]);
	Utility::storeFloatInNative(amx, params[5], position[2]);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetItemPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[1]), static_cast<int>(params[2]));
	Eigen::Vector3f newpos = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (o)
			{
				Utility::setObjectPosition(o, newpos);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (p)
			{
				Eigen::Vector3f position = p->position;
				p->position = newpos;
				if (position[0] != p->position[0] || position[1] != p->position[1])
				{
					if (p->cell)
					{
						core->getGrid()->removePickup(p, true);
					}
				}
				Utility::recreatePlayerPickups(p);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (c)
			{
				Eigen::Vector3f position = c->position;
				c->position = newpos;
				if (position[0] != c->position[0] || position[1] != c->position[1])
				{
					if (c->cell)
					{
						core->getGrid()->removeCheckpoint(c, true);
					}
				}
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleCheckpoint == c->checkpointId)
					{
						ompgdk::DisablePlayerCheckpoint(p->first);
						p->second.activeCheckpoint = 0;
						p->second.visibleCheckpoint = 0;
					}
				}
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (r)
			{
				Eigen::Vector3f position = r->position;
				r->position = newpos;
				if (position[0] != r->position[0] || position[1] != r->position[1])
				{
					if (r->cell)
					{
						core->getGrid()->removeRaceCheckpoint(r, true);
					}
				}
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleRaceCheckpoint == r->raceCheckpointId)
					{
						ompgdk::DisablePlayerRaceCheckpoint(p->first);
						p->second.activeRaceCheckpoint = 0;
						p->second.visibleRaceCheckpoint = 0;
					}
				}
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (m)
			{
				Eigen::Vector3f position = m->position;
				m->position = newpos;
				if (position[0] != m->position[0] || position[1] != m->position[1])
				{
					if (m->cell)
					{
						core->getGrid()->removeMapIcon(m, true);
					}
				}
				Streaming::recreateForViewers<Streaming::MapIconTraits>(m);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (t)
			{
				Eigen::Vector3f position = t->position;
				t->position = newpos;
				if (position[0] != t->position[0] || position[1] != t->position[1])
				{
					if (t->cell)
					{
						core->getGrid()->removeTextLabel(t, true);
					}
				}
				Streaming::recreateForViewers<Streaming::TextLabelTraits>(t);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (a)
			{
				switch (a->type)
				{
					case STREAMER_AREA_TYPE_CIRCLE:
					{
						a->position = Eigen::Vector2f(newpos.head<2>());
						break;
					}
					case STREAMER_AREA_TYPE_SPHERE:
					{
						a->position = newpos;
						break;
					}
					default:
					{
						Utility::logError("Streamer_SetItemPos: Invalid area type specified (only circles and spheres are supported).");
						return 0;
					}
				}
				core->getGrid()->removeArea(a, true);
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (a)
			{
				Eigen::Vector3f position = a->position;
				a->position = newpos;
				if (position[0] != a->position[0] || position[1] != a->position[1])
				{
					if (a->cell)
					{
						core->getGrid()->removeActor(a, true);
					}
				}
				Utility::recreateInternalActors(*a);
				return 1;
			}
			break;
		}
		default:
		{
			Utility::logError("Streamer_SetItemPos: Invalid type specified.");
			return 0;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetItemOffset(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	Eigen::Vector3f positionOffset = Eigen::Vector3f::Zero();
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		positionOffset = item->positionOffset;
	});
	if (lookup != Utility::ITEM_FOUND)
	{
		return Utility::finishItemLookup(lookup, "Streamer_GetItemPosOffset", 0);
	}
	Utility::storeFloatInNative(amx, params[3], positionOffset[0]);
	Utility::storeFloatInNative(amx, params[4], positionOffset[1]);
	Utility::storeFloatInNative(amx, params[5], positionOffset[2]);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetItemOffset(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[1]), static_cast<int>(params[2]));
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		item->positionOffset = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
		result = 1;
	});
	return Utility::finishItemLookup(lookup, "Streamer_SetItemPosOffset", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_SetPlayerLang(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	int language = static_cast<int>(params[2]);
	if (p->language == language)
	{
		return 1;
	}
	p->language = language;
	for (std::unordered_map<int, int>::iterator i = p->internalTextLabels.begin(); i != p->internalTextLabels.end(); ++i)
	{
		const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(i->first);
		if (t && !t->languageTexts.empty())
		{
			ompgdk::UpdatePlayer3DTextLabelText(p->playerId, i->second, t->color, Utility::getTextLabelTextForLanguage(t, language).c_str());
		}
	}
	for (std::unordered_map<int, int>::iterator i = p->internalObjects.begin(); i != p->internalObjects.end(); ++i)
	{
		const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(i->first);
		if (o)
		{
			for (std::unordered_map<int, Item::Object::Material>::iterator m = o->materials.begin(); m != o->materials.end(); ++m)
			{
				if (m->second.text && !m->second.text->languageTexts.empty())
				{
					ompgdk::SetPlayerObjectMaterialText(p->playerId, i->second, Utility::getMaterialTextForLanguage(m->second.text, language).c_str(), m->first, m->second.text->materialSize, m->second.text->fontFace.c_str(), m->second.text->fontSize, m->second.text->bold, m->second.text->fontColor, m->second.text->backColor, m->second.text->textAlignment);
				}
			}
		}
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetPlayerLang(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	return static_cast<cell>(p->language);
}
