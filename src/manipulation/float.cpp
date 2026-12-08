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

#include "float.h"
#include "../core.h"
#include "../streaming/item-traits.h"
#include "../utility.h"

using namespace Manipulation;

static int storeFloat(AMX *amx, cell output, float value)
{
	Utility::storeFloatInNative(amx, output, value);
	return 1;
}

template<typename T>
static bool getCommonFloatData(const T &item, int data, float &value)
{
	switch (data)
	{
		case StreamDistance:
		{
			value = item->streamDistance;
			return true;
		}
		case X:
		case Y:
		case Z:
		{
			value = item->position[data - X];
			return true;
		}
	}
	return false;
}

template<typename T>
static bool setCommonFloatData(const T &item, int data, float value, bool &reassign, bool &moved)
{
	switch (data)
	{
		case StreamDistance:
		{
			Utility::setItemStreamDistance(*item, value);
			reassign = true;
			return true;
		}
		case X:
		case Y:
		case Z:
		{
			item->position[data - X] = value;
			if (data != Z && item->cell)
			{
				reassign = true;
			}
			moved = true;
			return true;
		}
	}
	return false;
}

template<typename T>
static int getCommonFloatDataOrError(AMX *amx, cell output, const T &item, int data)
{
	float value = 0.0f;
	if (getCommonFloatData(item, data, value))
	{
		return storeFloat(amx, output, value);
	}
	return reportError("Streamer_GetFloatData", InvalidData);
}

template<typename Position>
static float *getAreaCentreAxis(Position &position, int type, int axis)
{
	switch (type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			if (axis < 2)
			{
				return &std::get<Eigen::Vector2f>(position)[axis];
			}
			break;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			return &std::get<Eigen::Vector3f>(position)[axis];
		}
	}
	return nullptr;
}

static float *getAreaBoundAxis(Item::Area &area, bool max, int axis)
{
	switch (area.type)
	{
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			if (axis < 2)
			{
				Box2d &box = std::get<Box2d>(area.position);
				return max ? &box.max_corner()[axis] : &box.min_corner()[axis];
			}
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			Box3d &box = std::get<Box3d>(area.position);
			return max ? &box.max_corner()[axis] : &box.min_corner()[axis];
		}
		case STREAMER_AREA_TYPE_CYLINDER:
		case STREAMER_AREA_TYPE_POLYGON:
		{
			if (axis == 2)
			{
				return &area.height[max ? 1 : 0];
			}
			break;
		}
	}
	return nullptr;
}

static int labelPositionData(int data)
{
	if (data >= AttachOffsetX && data <= AttachOffsetZ)
	{
		return X + data - AttachOffsetX;
	}
	return data;
}

int Manipulation::getFloatData(AMX *amx, cell *params)
{
	int error = -1;
	const int data = static_cast<int>(params[3]);
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(static_cast<int>(params[2]));
			if (o == core->getData()->objects.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case AttachOffsetX:
				case AttachOffsetY:
				case AttachOffsetZ:
				{
					return o->second->attach ? storeFloat(amx, params[4], o->second->attach->positionOffset[data - AttachOffsetX]) : 0;
				}
				case AttachRX:
				case AttachRY:
				case AttachRZ:
				{
					return o->second->attach ? storeFloat(amx, params[4], o->second->attach->rotation[data - AttachRX]) : 0;
				}
				case AttachX:
				case AttachY:
				case AttachZ:
				{
					return o->second->attach ? storeFloat(amx, params[4], o->second->attach->position[data - AttachX]) : 0;
				}
				case DrawDistance:
				{
					return storeFloat(amx, params[4], o->second->drawDistance);
				}
				case MoveSpeed:
				{
					return o->second->move ? storeFloat(amx, params[4], o->second->move->speed) : 0;
				}
				case MoveRX:
				case MoveRY:
				case MoveRZ:
				{
					return o->second->move ? storeFloat(amx, params[4], std::get<0>(o->second->move->rotation)[data - MoveRX]) : 0;
				}
				case MoveX:
				case MoveY:
				case MoveZ:
				{
					return o->second->move ? storeFloat(amx, params[4], std::get<0>(o->second->move->position)[data - MoveX]) : 0;
				}
				case RX:
				case RY:
				case RZ:
				{
					return storeFloat(amx, params[4], o->second->rotation[data - RX]);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], o->second, data);
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.find(static_cast<int>(params[2]));
			if (p == core->getData()->pickups.end())
			{
				error = InvalidId;
				break;
			}
			return getCommonFloatDataOrError(amx, params[4], p->second, data);
		}
		case STREAMER_TYPE_CP:
		{
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.find(static_cast<int>(params[2]));
			if (c == core->getData()->checkpoints.end())
			{
				error = InvalidId;
				break;
			}
			if (data == Size)
			{
				return storeFloat(amx, params[4], c->second->size);
			}
			return getCommonFloatDataOrError(amx, params[4], c->second, data);
		}
		case STREAMER_TYPE_RACE_CP:
		{
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.find(static_cast<int>(params[2]));
			if (r == core->getData()->raceCheckpoints.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case NextX:
				case NextY:
				case NextZ:
				{
					return storeFloat(amx, params[4], r->second->next[data - NextX]);
				}
				case Size:
				{
					return storeFloat(amx, params[4], r->second->size);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], r->second, data);
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.find(static_cast<int>(params[2]));
			if (m == core->getData()->mapIcons.end())
			{
				error = InvalidId;
				break;
			}
			return getCommonFloatDataOrError(amx, params[4], m->second, data);
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[2]));
			if (t == core->getData()->textLabels.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case AttachX:
				case AttachY:
				case AttachZ:
				{
					return t->second->attach ? storeFloat(amx, params[4], t->second->attach->position[data - AttachX]) : 0;
				}
				case DrawDistance:
				{
					return storeFloat(amx, params[4], t->second->drawDistance);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], t->second, labelPositionData(data));
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.find(static_cast<int>(params[2]));
			if (a == core->getData()->areas.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case AttachX:
				case AttachY:
				case AttachZ:
				{
					if (a->second->attach)
					{
						float *value = getAreaCentreAxis(a->second->attach->position, a->second->type, data - AttachX);
						if (value)
						{
							return storeFloat(amx, params[4], *value);
						}
					}
					return 0;
				}
				case AttachOffsetX:
				case AttachOffsetY:
				case AttachOffsetZ:
				{
					return a->second->attach ? storeFloat(amx, params[4], a->second->attach->positionOffset[data - AttachOffsetX]) : 0;
				}
				case MaxX:
				case MaxY:
				case MaxZ:
				case MinX:
				case MinY:
				case MinZ:
				{
					const bool max = data <= MaxZ;
					float *value = getAreaBoundAxis(*a->second, max, data - (max ? MaxX : MinX));
					return value ? storeFloat(amx, params[4], *value) : 0;
				}
				case Size:
				{
					return storeFloat(amx, params[4], a->second->size);
				}
				case X:
				case Y:
				case Z:
				{
					float *value = getAreaCentreAxis(a->second->position, a->second->type, data - X);
					return value ? storeFloat(amx, params[4], *value) : 0;
				}
			}
			error = InvalidData;
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.find(static_cast<int>(params[2]));
			if (a == core->getData()->actors.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case Health:
				{
					return storeFloat(amx, params[4], a->second->health);
				}
				case Rotation:
				{
					return storeFloat(amx, params[4], a->second->rotation);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], a->second, data);
		}
		default:
		{
			error = InvalidType;
			break;
		}
	}
	return reportError("Streamer_GetFloatData", error);
}

int Manipulation::setFloatData(AMX *amx, cell *params)
{
	int error = -1;
	const int data = static_cast<int>(params[3]);
	const float value = amx_ctof(params[4]);
	bool reassign = false, update = false, sendPosition = false, sendRotation = false;
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(static_cast<int>(params[2]));
			if (o == core->getData()->objects.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case AttachOffsetX:
				case AttachOffsetY:
				case AttachOffsetZ:
				{
					if (o->second->attach)
					{
						o->second->attach->positionOffset[data - AttachOffsetX] = value;
						update = true;
					}
					break;
				}
				case AttachRX:
				case AttachRY:
				case AttachRZ:
				{
					if (o->second->attach)
					{
						o->second->attach->rotation[data - AttachRX] = value;
						update = true;
					}
					break;
				}
				case DrawDistance:
				{
					o->second->drawDistance = value;
					update = true;
					break;
				}
				case MoveRX:
				case MoveRY:
				case MoveRZ:
				case MoveSpeed:
				case MoveX:
				case MoveY:
				case MoveZ:
				{
					Utility::logError("Streamer_SetFloatData: Use MoveDynamicObject to adjust moving object data.");
					return 0;
				}
				case RX:
				case RY:
				case RZ:
				{
					o->second->rotation[data - RX] = value;
					if (o->second->attach || o->second->move)
					{
						update = true;
					}
					else
					{
						sendRotation = true;
					}
					break;
				}
				case X:
				case Y:
				case Z:
				{
					if (o->second->move)
					{
						Utility::logError("Streamer_SetFloatData: Object is currently moving and must be stopped first.");
						return 0;
					}
					setCommonFloatData(o->second, data, value, reassign, o->second->attach ? update : sendPosition);
					break;
				}
				default:
				{
					if (!setCommonFloatData(o->second, data, value, reassign, update))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeObject(o->second, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::ObjectTraits>(o->second);
			}
			else if (sendPosition)
			{
				Utility::sendObjectPosition(*o->second);
			}
			else if (sendRotation)
			{
				Utility::sendObjectRotation(*o->second);
			}
			if (reassign || update || sendPosition || sendRotation)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.find(static_cast<int>(params[2]));
			if (p == core->getData()->pickups.end())
			{
				error = InvalidId;
				break;
			}
			if (!setCommonFloatData(p->second, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removePickup(p->second, true);
			}
			if (update)
			{
				Utility::recreatePlayerPickups(p->second);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.find(static_cast<int>(params[2]));
			if (c == core->getData()->checkpoints.end())
			{
				error = InvalidId;
				break;
			}
			if (data == Size)
			{
				c->second->size = value;
				update = true;
			}
			else if (!setCommonFloatData(c->second, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeCheckpoint(c->second, true);
			}
			if (update)
			{
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleCheckpoint == c->first)
					{
						ompgdk::DisablePlayerCheckpoint(p->first);
						p->second.activeCheckpoint = 0;
						p->second.visibleCheckpoint = 0;
					}
				}
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.find(static_cast<int>(params[2]));
			if (r == core->getData()->raceCheckpoints.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case NextX:
				case NextY:
				case NextZ:
				{
					r->second->next[data - NextX] = value;
					update = true;
					break;
				}
				case Size:
				{
					r->second->size = value;
					update = true;
					break;
				}
				default:
				{
					if (!setCommonFloatData(r->second, data, value, reassign, update))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeRaceCheckpoint(r->second, true);
			}
			if (update)
			{
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleRaceCheckpoint == r->first)
					{
						ompgdk::DisablePlayerRaceCheckpoint(p->first);
						p->second.activeRaceCheckpoint = 0;
						p->second.visibleRaceCheckpoint = 0;
					}
				}
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.find(static_cast<int>(params[2]));
			if (m == core->getData()->mapIcons.end())
			{
				error = InvalidId;
				break;
			}
			if (!setCommonFloatData(m->second, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeMapIcon(m->second, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::MapIconTraits>(m->second);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[2]));
			if (t == core->getData()->textLabels.end())
			{
				error = InvalidId;
				break;
			}
			if (data == DrawDistance)
			{
				t->second->drawDistance = value;
				update = true;
			}
			else if (!setCommonFloatData(t->second, labelPositionData(data), value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeTextLabel(t->second, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::TextLabelTraits>(t->second);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.find(static_cast<int>(params[2]));
			if (a == core->getData()->areas.end())
			{
				error = InvalidId;
				break;
			}
			if (a->second->attach)
			{
				a->second->attach->sourceKnown = false;
			}
			switch (data)
			{
				case AttachOffsetX:
				case AttachOffsetY:
				case AttachOffsetZ:
				{
					if (!a->second->attach)
					{
						return 0;
					}
					a->second->attach->positionOffset[data - AttachOffsetX] = value;
					return 1;
				}
				case MaxX:
				case MaxY:
				case MaxZ:
				case MinX:
				case MinY:
				case MinZ:
				{
					const bool max = data <= MaxZ;
					const int axis = data - (max ? MaxX : MinX);
					float *bound = getAreaBoundAxis(*a->second, max, axis);
					if (!bound)
					{
						return 0;
					}
					*bound = value;
					if (axis == 2)
					{
						return 1;
					}
					reassign = true;
					break;
				}
				case Size:
				{
					switch (a->second->type)
					{
						case STREAMER_AREA_TYPE_CIRCLE:
						case STREAMER_AREA_TYPE_CYLINDER:
						case STREAMER_AREA_TYPE_SPHERE:
						{
							a->second->comparableSize = value * value;
							a->second->size = value;
							reassign = true;
							break;
						}
					}
					break;
				}
				case X:
				case Y:
				case Z:
				{
					float *centre = getAreaCentreAxis(a->second->position, a->second->type, data - X);
					if (!centre)
					{
						return 0;
					}
					*centre = value;
					if (data == Z)
					{
						return 1;
					}
					reassign = true;
					break;
				}
				default:
				{
					error = InvalidData;
					break;
				}
			}
			if (!reassign)
			{
				break;
			}
			switch (a->second->type)
			{
				case STREAMER_AREA_TYPE_RECTANGLE:
				{
					Box2d &box = std::get<Box2d>(a->second->position);
					boost::geometry::correct(box);
					a->second->comparableSize = static_cast<float>(boost::geometry::comparable_distance(box.min_corner(), box.max_corner()));
					a->second->size = static_cast<float>(boost::geometry::distance(box.min_corner(), box.max_corner()));
					break;
				}
				case STREAMER_AREA_TYPE_CUBOID:
				{
					Box3d &box = std::get<Box3d>(a->second->position);
					boost::geometry::correct(box);
					const Eigen::Vector2f min(box.min_corner()[0], box.min_corner()[1]);
					const Eigen::Vector2f max(box.max_corner()[0], box.max_corner()[1]);
					a->second->comparableSize = static_cast<float>(boost::geometry::comparable_distance(min, max));
					a->second->size = static_cast<float>(boost::geometry::distance(min, max));
					break;
				}
			}
			core->getGrid()->removeArea(a->second, true);
			return 1;
		}
		case STREAMER_TYPE_ACTOR:
		{
			std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.find(static_cast<int>(params[2]));
			if (a == core->getData()->actors.end())
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case Health:
				{
					a->second->health = value;
					Utility::sendInternalActorsHealth(*a->second);
					return 1;
				}
				case Rotation:
				{
					a->second->rotation = value;
					update = true;
					break;
				}
				default:
				{
					if (!setCommonFloatData(a->second, data, value, reassign, sendPosition))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeActor(a->second, true);
			}
			if (update)
			{
				Utility::recreateInternalActors(*a->second);
			}
			else if (sendPosition)
			{
				Utility::sendInternalActorsPosition(*a->second);
			}
			if (reassign || update || sendPosition)
			{
				return 1;
			}
			break;
		}
		default:
		{
			error = InvalidType;
			break;
		}
	}
	return reportError("Streamer_SetFloatData", error);
}
