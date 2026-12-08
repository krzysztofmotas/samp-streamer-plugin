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
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(static_cast<int>(params[2]));
			if (o != core->getData()->objects.end())
			{
				if (getCommonIntData(o->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						if (o->second->attach)
						{
							return o->second->attach->object;
						}
						return INVALID_STREAMER_ID;
					}
					case AttachedPlayer:
					{
						if (o->second->attach)
						{
							return o->second->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (o->second->attach)
						{
							return o->second->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case ModelId:
					{
						return o->second->modelId;
					}
					case SyncRotation:
					{
						if (o->second->attach)
						{
							if (o->second->attach->object != INVALID_STREAMER_ID)
							{
								return o->second->attach->syncRotation != 0;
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
			std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.find(static_cast<int>(params[2]));
			if (p != core->getData()->pickups.end())
			{
				if (getCommonIntData(p->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case ModelId:
					{
						return p->second->modelId;
					}
					case Type:
					{
						return p->second->type;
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
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.find(static_cast<int>(params[2]));
			if (c != core->getData()->checkpoints.end())
			{
				if (getCommonIntData(c->second, static_cast<int>(params[3]), result))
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
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.find(static_cast<int>(params[2]));
			if (r != core->getData()->raceCheckpoints.end())
			{
				if (getCommonIntData(r->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Type:
					{
						return r->second->type;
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
			std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.find(static_cast<int>(params[2]));
			if (m != core->getData()->mapIcons.end())
			{
				if (getCommonIntData(m->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Color:
					{
						return m->second->color;
					}
					case Style:
					{
						return m->second->style;
					}
					case Type:
					{
						return m->second->type;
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
			std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[2]));
			if (t != core->getData()->textLabels.end())
			{
				if (getCommonIntData(t->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedPlayer:
					{
						if (t->second->attach)
						{
							return t->second->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (t->second->attach)
						{
							return t->second->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case Color:
					{
						return t->second->color;
					}
					case TestLOS:
					{
						return t->second->testLOS;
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
			std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.find(static_cast<int>(params[2]));
			if (a != core->getData()->areas.end())
			{
				if (getCommonIntData(a->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedObject:
					{
						if (a->second->attach)
						{
							return std::get<0>(a->second->attach->object);
						}
						return INVALID_STREAMER_ID;
					}
					case AttachedPlayer:
					{
						if (a->second->attach)
						{
							return a->second->attach->player;
						}
						return INVALID_PLAYER_ID;
					}
					case AttachedVehicle:
					{
						if (a->second->attach)
						{
							return a->second->attach->vehicle;
						}
						return INVALID_VEHICLE_ID;
					}
					case Type:
					{
						return a->second->type;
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
			std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.find(static_cast<int>(params[2]));
			if (a != core->getData()->actors.end())
			{
				if (getCommonIntData(a->second, static_cast<int>(params[3]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Invulnerable:
					{
						return a->second->invulnerable;
					}
					case ModelId:
					{
						return a->second->modelId;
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
			std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.find(static_cast<int>(params[2]));
			if (o != core->getData()->objects.end())
			{
				if (setCommonIntData(o->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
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
							if (o->second->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->second->attach = std::make_shared<Item::Object::Attach>();
							o->second->attach->player = INVALID_PLAYER_ID;
							o->second->attach->vehicle = INVALID_VEHICLE_ID;
							o->second->attach->object = static_cast<int>(params[4]);
							o->second->attach->positionOffset.setZero();
							o->second->attach->rotation.setZero();
							o->second->attach->syncRotation = true;
							Utility::extendAttachedObjectStreamDistance(*o->second);
							core->getStreamer()->attachedObjects.insert(o->second);
							update = true;
						}
						else
						{
							if (o->second->attach)
							{
								if (o->second->attach->object != INVALID_STREAMER_ID)
								{
									Utility::restoreObjectStreamDistance(*o->second);
									o->second->attach.reset();
									core->getStreamer()->attachedObjects.erase(o->second);
									core->getGrid()->removeObject(o->second, true);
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
							if (o->second->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->second->attach = std::make_shared<Item::Object::Attach>();
							o->second->attach->object = INVALID_STREAMER_ID;
							o->second->attach->vehicle = INVALID_VEHICLE_ID;
							o->second->attach->player = static_cast<int>(params[4]);
							o->second->attach->positionOffset.setZero();
							o->second->attach->rotation.setZero();
							core->getStreamer()->attachedObjects.insert(o->second);
							update = true;
						}
						else
						{
							if (o->second->attach)
							{
								if (o->second->attach->player != INVALID_PLAYER_ID)
								{
									o->second->attach.reset();
									core->getStreamer()->attachedObjects.erase(o->second);
									core->getGrid()->removeObject(o->second, true);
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
							if (o->second->move)
							{
								Utility::logError("Streamer_SetIntData: Object is currently moving and must be stopped first.");
								return 0;
							}
							o->second->attach = std::make_shared<Item::Object::Attach>();
							o->second->attach->object = INVALID_STREAMER_ID;
							o->second->attach->player = INVALID_PLAYER_ID;
							o->second->attach->vehicle = static_cast<int>(params[4]);
							o->second->attach->positionOffset.setZero();
							o->second->attach->rotation.setZero();
							core->getStreamer()->attachedObjects.insert(o->second);
							update = true;
						}
						else
						{
							if (o->second->attach)
							{
								if (o->second->attach->vehicle != INVALID_VEHICLE_ID)
								{
									o->second->attach.reset();
									core->getStreamer()->attachedObjects.erase(o->second);
									core->getGrid()->removeObject(o->second, true);
									update = true;
								}
							}
						}
						break;
					}
					case ModelId:
					{
						o->second->modelId = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case SyncRotation:
					{
						if (o->second->attach)
						{
							if (o->second->attach->object != INVALID_STREAMER_ID)
							{
								o->second->attach->syncRotation = static_cast<int>(params[4]) != 0;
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
					Streaming::recreateForViewers<Streaming::ObjectTraits>(o->second);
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
			std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.find(static_cast<int>(params[2]));
			if (p != core->getData()->pickups.end())
			{
				if (setCommonIntData(p->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case ModelId:
					{
						p->second->modelId = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Type:
					{
						p->second->type = static_cast<int>(params[4]);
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
					Utility::recreatePlayerPickups(p->second);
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
			std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.find(static_cast<int>(params[2]));
			if (c != core->getData()->checkpoints.end())
			{
				if (setCommonIntData(c->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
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
			std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.find(static_cast<int>(params[2]));
			if (r != core->getData()->raceCheckpoints.end())
			{
				if (setCommonIntData(r->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Type:
					{
						r->second->type = static_cast<int>(params[4]);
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
						if (p->second.visibleRaceCheckpoint == r->first)
						{
							ompgdk::DisablePlayerRaceCheckpoint(p->first);
							p->second.delayedRaceCheckpoint = r->first;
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
			std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.find(static_cast<int>(params[2]));
			if (m != core->getData()->mapIcons.end())
			{
				if (setCommonIntData(m->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Color:
					{
						m->second->color = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Style:
					{
						m->second->style = static_cast<int>(params[4]);
						update = true;
						break;
					}
					case Type:
					{
						m->second->type = static_cast<int>(params[4]);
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
					Streaming::recreateForViewers<Streaming::MapIconTraits>(m->second);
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
			std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[2]));
			if (t != core->getData()->textLabels.end())
			{
				if (setCommonIntData(t->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case AttachedPlayer:
					{
						if (static_cast<int>(params[4]) != INVALID_PLAYER_ID)
						{
							t->second->attach = std::make_shared<Item::TextLabel::Attach>();
							t->second->attach->player = static_cast<int>(params[4]);
							t->second->attach->vehicle = INVALID_VEHICLE_ID;
							core->getStreamer()->attachedTextLabels.insert(t->second);
							update = true;
						}
						else
						{
							if (t->second->attach)
							{
								if (t->second->attach->player != INVALID_PLAYER_ID)
								{
									t->second->attach.reset();
									core->getStreamer()->attachedTextLabels.erase(t->second);
									core->getGrid()->removeTextLabel(t->second, true);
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
							t->second->attach = std::make_shared<Item::TextLabel::Attach>();
							t->second->attach->player = INVALID_PLAYER_ID;
							t->second->attach->vehicle = static_cast<int>(params[4]);
							core->getStreamer()->attachedTextLabels.insert(t->second);
							update = true;
						}
						else
						{
							if (t->second->attach)
							{
								if (t->second->attach->vehicle != INVALID_VEHICLE_ID)
								{
									t->second->attach.reset();
									core->getStreamer()->attachedTextLabels.erase(t->second);
									core->getGrid()->removeTextLabel(t->second, true);
									update = true;
								}
							}
						}
						break;
					}
					case Color:
					{
						t->second->color = static_cast<int>(params[4]);
						Utility::sendTextLabelText(t->second);
						return 1;
						break;
					}
					case TestLOS:
					{
						t->second->testLOS = static_cast<int>(params[4]) != 0;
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
					if (t->second->attach)
					{
						if (t->second->position.cwiseAbs().maxCoeff() > 50.0f)
						{
							t->second->position.setZero();
						}
					}
					Streaming::recreateForViewers<Streaming::TextLabelTraits>(t->second);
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
			std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.find(static_cast<int>(params[2]));
			if (a != core->getData()->areas.end())
			{
				if (a->second->attach)
				{
					a->second->attach->sourceKnown = false;
				}
				if (setCommonIntData(a->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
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
							a->second->attach = std::make_shared<Item::Area::Attach>();
							a->second->attach->object = std::make_tuple(INVALID_STREAMER_ID, STREAMER_OBJECT_TYPE_DYNAMIC, INVALID_PLAYER_ID);
							a->second->attach->vehicle = INVALID_VEHICLE_ID;
							a->second->attach->position = a->second->position;
							a->second->attach->player = static_cast<int>(params[4]);
							core->getStreamer()->attachedAreas.insert(a->second);
							return 1;
						}
						else
						{
							if (a->second->attach)
							{
								if (a->second->attach->player != INVALID_PLAYER_ID)
								{
									a->second->attach.reset();
									core->getStreamer()->attachedAreas.erase(a->second);
									core->getGrid()->removeArea(a->second, true);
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
							a->second->attach = std::make_shared<Item::Area::Attach>();
							a->second->attach->object = std::make_tuple(INVALID_STREAMER_ID, STREAMER_OBJECT_TYPE_DYNAMIC, INVALID_PLAYER_ID);
							a->second->attach->player = INVALID_PLAYER_ID;
							a->second->attach->position = a->second->position;
							a->second->attach->vehicle = static_cast<int>(params[4]);
							core->getStreamer()->attachedAreas.insert(a->second);
							return 1;
						}
						else
						{
							if (a->second->attach)
							{
								if (a->second->attach->vehicle != INVALID_VEHICLE_ID)
								{
									a->second->attach.reset();
									core->getStreamer()->attachedAreas.erase(a->second);
									core->getGrid()->removeArea(a->second, true);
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
			std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.find(static_cast<int>(params[2]));
			if (a != core->getData()->actors.end())
			{
				if (setCommonIntData(a->second, static_cast<int>(params[3]), static_cast<int>(params[4]), result))
				{
					return result;
				}
				switch (static_cast<int>(params[3]))
				{
					case Invulnerable:
					{
						a->second->invulnerable = static_cast<int>(params[4]) != 0;
						update = true;
						break;
					}
					case ModelId:
					{
						a->second->modelId = static_cast<int>(params[4]);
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
					Utility::recreateInternalActors(*a->second);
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
