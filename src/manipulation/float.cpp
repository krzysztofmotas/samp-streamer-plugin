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
#include "../utility/item-lookup.h"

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
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (!o)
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
					return o->attach ? storeFloat(amx, params[4], o->attach->positionOffset[data - AttachOffsetX]) : 0;
				}
				case AttachRX:
				case AttachRY:
				case AttachRZ:
				{
					return o->attach ? storeFloat(amx, params[4], o->attach->rotation[data - AttachRX]) : 0;
				}
				case AttachX:
				case AttachY:
				case AttachZ:
				{
					return o->attach ? storeFloat(amx, params[4], o->attach->position[data - AttachX]) : 0;
				}
				case DrawDistance:
				{
					return storeFloat(amx, params[4], o->drawDistance);
				}
				case MoveSpeed:
				{
					return o->move ? storeFloat(amx, params[4], o->move->speed) : 0;
				}
				case MoveRX:
				case MoveRY:
				case MoveRZ:
				{
					return o->move ? storeFloat(amx, params[4], std::get<0>(o->move->rotation)[data - MoveRX]) : 0;
				}
				case MoveX:
				case MoveY:
				case MoveZ:
				{
					return o->move ? storeFloat(amx, params[4], std::get<0>(o->move->position)[data - MoveX]) : 0;
				}
				case RX:
				case RY:
				case RZ:
				{
					return storeFloat(amx, params[4], o->rotation[data - RX]);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], o, data);
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (!p)
			{
				error = InvalidId;
				break;
			}
			return getCommonFloatDataOrError(amx, params[4], p, data);
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (!c)
			{
				error = InvalidId;
				break;
			}
			if (data == Size)
			{
				return storeFloat(amx, params[4], c->size);
			}
			return getCommonFloatDataOrError(amx, params[4], c, data);
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (!r)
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
					return storeFloat(amx, params[4], r->next[data - NextX]);
				}
				case Size:
				{
					return storeFloat(amx, params[4], r->size);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], r, data);
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (!m)
			{
				error = InvalidId;
				break;
			}
			return getCommonFloatDataOrError(amx, params[4], m, data);
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (!t)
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
					return t->attach ? storeFloat(amx, params[4], t->attach->position[data - AttachX]) : 0;
				}
				case DrawDistance:
				{
					return storeFloat(amx, params[4], t->drawDistance);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], t, labelPositionData(data));
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (!a)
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
					if (a->attach)
					{
						float *value = getAreaCentreAxis(a->attach->position, a->type, data - AttachX);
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
					return a->attach ? storeFloat(amx, params[4], a->attach->positionOffset[data - AttachOffsetX]) : 0;
				}
				case MaxX:
				case MaxY:
				case MaxZ:
				case MinX:
				case MinY:
				case MinZ:
				{
					const bool max = data <= MaxZ;
					float *value = getAreaBoundAxis(*a, max, data - (max ? MaxX : MinX));
					return value ? storeFloat(amx, params[4], *value) : 0;
				}
				case Size:
				{
					return storeFloat(amx, params[4], a->size);
				}
				case X:
				case Y:
				case Z:
				{
					float *value = getAreaCentreAxis(a->position, a->type, data - X);
					return value ? storeFloat(amx, params[4], *value) : 0;
				}
			}
			error = InvalidData;
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (!a)
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case Health:
				{
					return storeFloat(amx, params[4], a->health);
				}
				case Rotation:
				{
					return storeFloat(amx, params[4], a->rotation);
				}
			}
			return getCommonFloatDataOrError(amx, params[4], a, data);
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
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (!o)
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
					if (o->attach)
					{
						o->attach->positionOffset[data - AttachOffsetX] = value;
						update = true;
					}
					break;
				}
				case AttachRX:
				case AttachRY:
				case AttachRZ:
				{
					if (o->attach)
					{
						o->attach->rotation[data - AttachRX] = value;
						update = true;
					}
					break;
				}
				case DrawDistance:
				{
					o->drawDistance = value;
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
					o->rotation[data - RX] = value;
					if (o->attach || o->move)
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
					if (o->move)
					{
						Utility::logError("Streamer_SetFloatData: Object is currently moving and must be stopped first.");
						return 0;
					}
					setCommonFloatData(o, data, value, reassign, o->attach ? update : sendPosition);
					break;
				}
				default:
				{
					if (!setCommonFloatData(o, data, value, reassign, update))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeObject(o, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::ObjectTraits>(o);
			}
			else if (sendPosition)
			{
				Utility::sendObjectPosition(*o);
			}
			else if (sendRotation)
			{
				Utility::sendObjectRotation(*o);
			}
			if (reassign || update || sendPosition || sendRotation)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (!p)
			{
				error = InvalidId;
				break;
			}
			if (!setCommonFloatData(p, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removePickup(p, true);
			}
			if (update)
			{
				Utility::recreatePlayerPickups(p);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (!c)
			{
				error = InvalidId;
				break;
			}
			if (data == Size)
			{
				c->size = value;
				update = true;
			}
			else if (!setCommonFloatData(c, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeCheckpoint(c, true);
			}
			if (update)
			{
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleCheckpoint == c->checkpointId)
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
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (!r)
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
					r->next[data - NextX] = value;
					update = true;
					break;
				}
				case Size:
				{
					r->size = value;
					update = true;
					break;
				}
				default:
				{
					if (!setCommonFloatData(r, data, value, reassign, update))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeRaceCheckpoint(r, true);
			}
			if (update)
			{
				for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
				{
					if (p->second.visibleRaceCheckpoint == r->raceCheckpointId)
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
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (!m)
			{
				error = InvalidId;
				break;
			}
			if (!setCommonFloatData(m, data, value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeMapIcon(m, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::MapIconTraits>(m);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (!t)
			{
				error = InvalidId;
				break;
			}
			if (data == DrawDistance)
			{
				t->drawDistance = value;
				update = true;
			}
			else if (!setCommonFloatData(t, labelPositionData(data), value, reassign, update))
			{
				error = InvalidData;
			}
			if (reassign)
			{
				core->getGrid()->removeTextLabel(t, true);
			}
			if (update)
			{
				Streaming::recreateForViewers<Streaming::TextLabelTraits>(t);
			}
			if (reassign || update)
			{
				return 1;
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (!a)
			{
				error = InvalidId;
				break;
			}
			if (a->attach)
			{
				a->attach->sourceKnown = false;
			}
			switch (data)
			{
				case AttachOffsetX:
				case AttachOffsetY:
				case AttachOffsetZ:
				{
					if (!a->attach)
					{
						return 0;
					}
					a->attach->positionOffset[data - AttachOffsetX] = value;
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
					float *bound = getAreaBoundAxis(*a, max, axis);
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
					switch (a->type)
					{
						case STREAMER_AREA_TYPE_CIRCLE:
						case STREAMER_AREA_TYPE_CYLINDER:
						case STREAMER_AREA_TYPE_SPHERE:
						{
							Utility::setAreaRadius(*a, value);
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
					float *centre = getAreaCentreAxis(a->position, a->type, data - X);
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
			Utility::updateAreaSize(*a);
			core->getGrid()->removeArea(a, true);
			return 1;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (!a)
			{
				error = InvalidId;
				break;
			}
			switch (data)
			{
				case Health:
				{
					a->health = value;
					Utility::sendInternalActorsHealth(*a);
					return 1;
				}
				case Rotation:
				{
					a->rotation = value;
					update = true;
					break;
				}
				default:
				{
					if (!setCommonFloatData(a, data, value, reassign, sendPosition))
					{
						error = InvalidData;
					}
					break;
				}
			}
			if (reassign)
			{
				core->getGrid()->removeActor(a, true);
			}
			if (update)
			{
				Utility::recreateInternalActors(*a);
			}
			else if (sendPosition)
			{
				Utility::sendInternalActorsPosition(*a);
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
