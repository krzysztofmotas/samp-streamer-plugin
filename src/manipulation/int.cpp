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

#include "int.h"
#include "../core.h"
#include "../streaming/item-traits.h"
#include "../utility.h"
#include "../utility/item-lookup.h"

using namespace Manipulation;

template<typename T>
static bool getCommonIntData(const T &item, int data, cell &result)
{
	switch (data)
	{
		case AreaId:
		{
			if constexpr (std::is_same<T, Item::SharedArea>::value)
			{
				return false;
			}
			else
			{
				result = Utility::getFirstValueInContainer(item->areas);
				return true;
			}
		}
		case ExtraId:
		{
			result = Utility::getFirstValueInContainer(item->extras);
			return true;
		}
		case InteriorId:
		{
			result = Utility::getFirstValueInContainer(item->interiors);
			return true;
		}
		case PlayerId:
		{
			result = Utility::getFirstValueInContainer(item->players);
			return true;
		}
		case Priority:
		{
			result = item->priority;
			return true;
		}
		case WorldId:
		{
			result = Utility::getFirstValueInContainer(item->worlds);
			return true;
		}
	}
	if (data & 0x40000000)
	{
		std::unordered_map<int, std::vector<int> >::const_iterator p = item->extraExtras.find(data & ~0xC0000000);
		if (p != item->extraExtras.end())
		{
			result = Utility::getFirstValueInContainer(p->second);
			return true;
		}
	}
	return false;
}

template<typename T>
static bool setCommonIntData(const T &item, int data, int value, cell &result)
{
	switch (data)
	{
		case AreaId:
		{
			if constexpr (std::is_same<T, Item::SharedArea>::value)
			{
				return false;
			}
			else
			{
				result = Utility::setFirstValueInContainer(item->areas, value) != 0;
				return true;
			}
		}
		case ExtraId:
		{
			result = Utility::setFirstValueInContainer(item->extras, value) != 0;
			return true;
		}
		case InteriorId:
		{
			result = Utility::setFirstValueInContainer(item->interiors, value) != 0;
			return true;
		}
		case PlayerId:
		{
			result = Utility::setFirstValueInContainer(item->players, value) != 0;
			return true;
		}
		case Priority:
		{
			item->priority = value;
			result = 1;
			return true;
		}
		case WorldId:
		{
			if constexpr (std::is_same<T, Item::SharedPickup>::value || std::is_same<T, Item::SharedActor>::value)
			{
				Utility::setFirstValueInContainer(item->worlds, value);
				Utility::ensureAnyWorld(item->worlds);
				result = 1;
			}
			else
			{
				result = Utility::setFirstValueInContainer(item->worlds, value) != 0;
			}
			return true;
		}
	}
	if (data & 0x40000000)
	{
		item->extraExtras[data & ~0xC0000000] = std::vector<int>(1, value);
		result = 1;
		return true;
	}
	return false;
}

static int finishLookup(const char *native, Utility::ItemLookup lookup, int error, cell result)
{
	switch (lookup)
	{
		case Utility::ITEM_INVALID_TYPE:
		{
			return reportError(native, InvalidType);
		}
		case Utility::ITEM_MISSING:
		{
			return reportError(native, InvalidId);
		}
		default:
		{
			break;
		}
	}
	if (error >= 0)
	{
		return reportError(native, error);
	}
	return static_cast<int>(result);
}


int Manipulation::getIntData(AMX *amx, cell *params)
{
	int error = -1;
	cell result = 0;
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (o)
			{
				if (getCommonIntData(o, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						if (o->attach)
						{
							return o->attach->object;
						}
						return INVALID_STREAMER_ID;
					}
					case AttachedPlayer:
					{
						if (o->attach)
						{
							return o->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (o->attach)
						{
							return o->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case ModelId:
					{
						return o->modelId;
					}
					case SyncRotation:
					{
						if (o->attach)
						{
							if (o->attach->object != INVALID_STREAMER_ID)
							{
								return o->attach->syncRotation != 0;
							}
						}
						return 0;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (p)
			{
				if (getCommonIntData(p, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case ModelId:
					{
						return p->modelId;
					}
					case Type:
					{
						return p->type;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (c)
			{
				if (getCommonIntData(c, static_cast<int>(params[3]), result))
				{
					return result;
				}
				error = InvalidData;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (r)
			{
				if (getCommonIntData(r, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Type:
					{
						return r->type;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (m)
			{
				if (getCommonIntData(m, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Color:
					{
						return m->color;
					}
					case Style:
					{
						return m->style;
					}
					case Type:
					{
						return m->type;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (t)
			{
				if (getCommonIntData(t, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedPlayer:
					{
						if (t->attach)
						{
							return t->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (t->attach)
						{
							return t->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case Color:
					{
						return t->color;
					}
					case TestLOS:
					{
						return t->testLOS;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (a)
			{
				if (getCommonIntData(a, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						if (a->attach)
						{
							return std::get<0>(a->attach->object);
						}
						return INVALID_STREAMER_ID;
					}
					case AttachedPlayer:
					{
						if (a->attach)
						{
							return a->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (a->attach)
						{
							return a->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case Type:
					{
						return a->type;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (a)
			{
				if (getCommonIntData(a, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Invulnerable:
					{
						return a->invulnerable;
					}
					case ModelId:
					{
						return a->modelId;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		default:
		{
			error = InvalidType;
			break;
		}
	}
	return reportError("Streamer_GetIntData", error);
}

int Manipulation::hasIntData(AMX *amx, cell *params)
{
	const int data = static_cast<int>(params[3]);
	int error = -1;
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withAnyItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		if (!(data & 0x40000000))
		{
			error = InvalidData;
			return;
		}
		result = item->extraExtras.find(data & ~0xC0000000) != item->extraExtras.end();
	});
	return finishLookup("Streamer_Has(Int|Array)Data", lookup, error, result);
}

int Manipulation::removeIntData(AMX *amx, cell *params)
{
	const int data = static_cast<int>(params[3]);
	int error = -1;
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withAnyItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		if (!(data & 0x40000000))
		{
			error = InvalidData;
			return;
		}
		result = static_cast<cell>(item->extraExtras.erase(data & ~0xC0000000));
	});
	return finishLookup("Streamer_RemoveIntData", lookup, error, result);
}

int Manipulation::setIntData(AMX *amx, cell *params)
{
	int error = -1;
	cell result = 0;
	bool update = false;
	switch (static_cast<int>(params[1]))
	{
		case STREAMER_TYPE_OBJECT:
		{
			const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[2]));
			if (o)
			{
				if (setCommonIntData(o, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						if (static_cast<int>(params[4]) != INVALID_STREAMER_ID)
						{
							// Now we have AttachPlayerObjectToObject built in, no need for YSF
							if (o->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->attach = std::make_shared<Item::Object::Attach>();
							o->attach->player = INVALID_PLAYER_ID;
							o->attach->vehicle = INVALID_VEHICLE_ID;
							o->attach->object = static_cast<int>(params[4]);
							o->attach->positionOffset.setZero();
							o->attach->rotation.setZero();
							o->attach->syncRotation = true;
							Utility::extendAttachedObjectStreamDistance(*o);
							core->getStreamer()->attachedObjects.insert(o);
							update = true;
						}
						else
						{
							if (o->attach)
							{
								if (o->attach->object != INVALID_STREAMER_ID)
								{
									Utility::restoreObjectStreamDistance(*o);
									o->attach.reset();
									core->getStreamer()->attachedObjects.erase(o);
									core->getGrid()->removeObject(o, true);
									update = true;
								}
							}
						}
						break;
					}
					case AttachedPlayer:
					{
						if (static_cast<int>(params[4]) != INVALID_PLAYER_ID)
						{
							if (o->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->attach = std::make_shared<Item::Object::Attach>();
							o->attach->object = INVALID_STREAMER_ID;
							o->attach->vehicle = INVALID_VEHICLE_ID;
							o->attach->player = static_cast<int>(params[4]);
							o->attach->positionOffset.setZero();
							o->attach->rotation.setZero();
							core->getStreamer()->attachedObjects.insert(o);
							update = true;
						}
						else
						{
							if (o->attach)
							{
								if (o->attach->player != INVALID_PLAYER_ID)
								{
									o->attach.reset();
									core->getStreamer()->attachedObjects.erase(o);
									core->getGrid()->removeObject(o, true);
									update = true;
								}
							}
						}
						break;
					}
					case AttachedVehicle:
					{
						if (static_cast<int>(params[4]) != INVALID_VEHICLE_ID)
						{
							if (o->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->attach = std::make_shared<Item::Object::Attach>();
							o->attach->object = INVALID_STREAMER_ID;
							o->attach->player = INVALID_PLAYER_ID;
							o->attach->vehicle = static_cast<int>(params[4]);
							o->attach->positionOffset.setZero();
							o->attach->rotation.setZero();
							core->getStreamer()->attachedObjects.insert(o);
							update = true;
						}
						else
						{
							if (o->attach)
							{
								if (o->attach->vehicle != INVALID_VEHICLE_ID)
								{
									o->attach.reset();
									core->getStreamer()->attachedObjects.erase(o);
									core->getGrid()->removeObject(o, true);
									update = true;
								}
							}
						}
						break;
					}
					case ModelId:
					{
						o->modelId = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case SyncRotation:
					{
						if (o->attach)
						{
							if (o->attach->object != INVALID_STREAMER_ID)
							{
								o->attach->syncRotation = static_cast<int>(params[4]) != 0;
								update = true;
							}
						}
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					Streaming::recreateForViewers<Streaming::ObjectTraits>(o);
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			const Item::SharedPickup &p = Utility::findItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[2]));
			if (p)
			{
				if (setCommonIntData(p, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case ModelId:
					{
						p->modelId = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Type:
					{
						p->type = static_cast<int>(params[4]);
						update = true;
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					Utility::recreatePlayerPickups(p);
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_CP:
		{
			const Item::SharedCheckpoint &c = Utility::findItem<STREAMER_TYPE_CP>(static_cast<int>(params[2]));
			if (c)
			{
				if (setCommonIntData(c, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				error = InvalidData;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_RACE_CP:
		{
			const Item::SharedRaceCheckpoint &r = Utility::findItem<STREAMER_TYPE_RACE_CP>(static_cast<int>(params[2]));
			if (r)
			{
				if (setCommonIntData(r, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Type:
					{
						r->type = static_cast<int>(params[4]);
						update = true;
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
					{
						if (p->second.visibleRaceCheckpoint == r->raceCheckpointId)
						{
							ompgdk::DisablePlayerRaceCheckpoint(p->first);
							p->second.delayedRaceCheckpoint = r->raceCheckpointId;
						}
					}
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			const Item::SharedMapIcon &m = Utility::findItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[2]));
			if (m)
			{
				if (setCommonIntData(m, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Color:
					{
						m->color = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Style:
					{
						m->style = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Type:
					{
						m->type = static_cast<int>(params[4]);
						update = true;
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					Streaming::recreateForViewers<Streaming::MapIconTraits>(m);
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[2]));
			if (t)
			{
				if (setCommonIntData(t, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedPlayer:
					{
						if (static_cast<int>(params[4]) != INVALID_PLAYER_ID)
						{
							t->attach = std::make_shared<Item::TextLabel::Attach>();
							t->attach->player = static_cast<int>(params[4]);
							t->attach->vehicle = INVALID_VEHICLE_ID;
							core->getStreamer()->attachedTextLabels.insert(t);
							update = true;
						}
						else
						{
							if (t->attach)
							{
								if (t->attach->player != INVALID_PLAYER_ID)
								{
									t->attach.reset();
									core->getStreamer()->attachedTextLabels.erase(t);
									core->getGrid()->removeTextLabel(t, true);
									update = true;
								}
							}
						}
						break;
					}
					case AttachedVehicle:
					{
						if (static_cast<int>(params[4]) != INVALID_VEHICLE_ID)
						{
							t->attach = std::make_shared<Item::TextLabel::Attach>();
							t->attach->player = INVALID_PLAYER_ID;
							t->attach->vehicle = static_cast<int>(params[4]);
							core->getStreamer()->attachedTextLabels.insert(t);
							update = true;
						}
						else
						{
							if (t->attach)
							{
								if (t->attach->vehicle != INVALID_VEHICLE_ID)
								{
									t->attach.reset();
									core->getStreamer()->attachedTextLabels.erase(t);
									core->getGrid()->removeTextLabel(t, true);
									update = true;
								}
							}
						}
						break;
					}
					case Color:
					{
						t->color = static_cast<int>(params[4]);
						Utility::sendTextLabelText(t);
						return 1;
						break;
					}
					case TestLOS:
					{
						t->testLOS = static_cast<int>(params[4]) != 0;
						update = true;
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					if (t->attach)
					{
						if (t->position.cwiseAbs().maxCoeff() > 50.0f)
						{
							t->position.setZero();
						}
					}
					Streaming::recreateForViewers<Streaming::TextLabelTraits>(t);
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_AREA:
		{
			const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[2]));
			if (a)
			{
				if (a->attach)
				{
					a->attach->sourceKnown = false;
				}
				if (setCommonIntData(a, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						Utility::logError("Streamer_SetIntData: Use AttachDynamicAreaToObject to adjust attached area data.");
						return 0;
					}
					case AttachedPlayer:
					{
						if (static_cast<int>(params[4]) != INVALID_PLAYER_ID)
						{
							a->attach = std::make_shared<Item::Area::Attach>();
							a->attach->object = std::make_tuple(INVALID_STREAMER_ID, STREAMER_OBJECT_TYPE_DYNAMIC, INVALID_PLAYER_ID);
							a->attach->vehicle = INVALID_VEHICLE_ID;
							a->attach->position = a->position;
							a->attach->player = static_cast<int>(params[4]);
							core->getStreamer()->attachedAreas.insert(a);
							return 1;
						}
						else
						{
							if (a->attach)
							{
								if (a->attach->player != INVALID_PLAYER_ID)
								{
									a->attach.reset();
									core->getStreamer()->attachedAreas.erase(a);
									core->getGrid()->removeArea(a, true);
									return 1;
								}
							}
						}
						return 0;
					}
					case AttachedVehicle:
					{
						if (static_cast<int>(params[4]) != INVALID_VEHICLE_ID)
						{
							a->attach = std::make_shared<Item::Area::Attach>();
							a->attach->object = std::make_tuple(INVALID_STREAMER_ID, STREAMER_OBJECT_TYPE_DYNAMIC, INVALID_PLAYER_ID);
							a->attach->player = INVALID_PLAYER_ID;
							a->attach->position = a->position;
							a->attach->vehicle = static_cast<int>(params[4]);
							core->getStreamer()->attachedAreas.insert(a);
							return 1;
						}
						else
						{
							if (a->attach)
							{
								if (a->attach->vehicle != INVALID_VEHICLE_ID)
								{
									a->attach.reset();
									core->getStreamer()->attachedAreas.erase(a);
									core->getGrid()->removeArea(a, true);
									return 1;
								}
							}
						}
						return 0;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		case STREAMER_TYPE_ACTOR:
		{
			const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[2]));
			if (a)
			{
				if (setCommonIntData(a, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Invulnerable:
					{
						a->invulnerable = static_cast<int>(params[4]) != 0;
						update = true;
						break;
					}
					case ModelId:
					{
						a->modelId = static_cast<int>(params[4]);
						update = true;
						break;
					}
					default:
					{
						error = InvalidData;
						break;
					}
				}
				if (update)
				{
					Utility::recreateInternalActors(*a);
				}
				return 1;
			}
			else
			{
				error = InvalidId;
			}
			break;
		}
		default:
		{
			error = InvalidType;
			break;
		}
	}
	return reportError("Streamer_SetIntData", error);
}
