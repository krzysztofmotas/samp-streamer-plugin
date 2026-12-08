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

#include "array.h"
#include "../core.h"
#include "../utility.h"

using namespace Manipulation;

template<typename T>
static void ensureItemAnyWorld(std::unordered_map<int, T> &items, int id, int data)
{
	if constexpr (std::is_same<T, Item::SharedPickup>::value || std::is_same<T, Item::SharedActor>::value)
	{
		if (data != WorldId)
		{
			return;
		}
		typename std::unordered_map<int, T>::iterator i = items.find(id);
		if (i != items.end())
		{
			Utility::ensureAnyWorld(i->second->worlds);
		}
	}
}

template<typename F>
static int withItems(int type, int data, int &error, F &&callback)
{
	switch (type)
	{
		case STREAMER_TYPE_OBJECT:
		{
			return callback(core->getData()->objects);
		}
		case STREAMER_TYPE_PICKUP:
		{
			return callback(core->getData()->pickups);
		}
		case STREAMER_TYPE_CP:
		{
			return callback(core->getData()->checkpoints);
		}
		case STREAMER_TYPE_RACE_CP:
		{
			return callback(core->getData()->raceCheckpoints);
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			return callback(core->getData()->mapIcons);
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			return callback(core->getData()->textLabels);
		}
		case STREAMER_TYPE_AREA:
		{
			if (data == AreaId)
			{
				error = InvalidData;
				return 0;
			}
			return callback(core->getData()->areas);
		}
		case STREAMER_TYPE_ACTOR:
		{
			return callback(core->getData()->actors);
		}
	}
	error = InvalidType;
	return 0;
}

template<typename T, typename F>
static int withArrayData(T &items, int id, int data, bool createCustom, int &error, F &&callback)
{
	typename T::iterator i = items.find(id);
	if (i == items.end())
	{
		error = InvalidId;
		return 0;
	}
	switch (data)
	{
		case AreaId:
		{
			return callback(i->second->areas);
		}
		case ExtraId:
		{
			return callback(i->second->extras);
		}
		case InteriorId:
		{
			return callback(i->second->interiors);
		}
		case PlayerId:
		{
			return callback(i->second->players);
		}
		case WorldId:
		{
			return callback(i->second->worlds);
		}
	}
	if (data & 0x40000000)
	{
		const int key = data & ~0xC0000000;
		if (createCustom)
		{
			std::vector<int> &values = i->second->extraExtras[key];
			values.clear();
			return callback(values);
		}
		std::unordered_map<int, std::vector<int> >::iterator p = i->second->extraExtras.find(key);
		if (p != i->second->extraExtras.end())
		{
			return callback(p->second);
		}
	}
	error = InvalidData;
	return 0;
}

enum ArrayDataAccess
{
	ARRAY_DATA_READ,
	ARRAY_DATA_MODIFY,
	ARRAY_DATA_REPLACE
};

template<typename F>
static int withItemArrayData(cell *params, ArrayDataAccess access, int &error, F &&callback)
{
	const int id = static_cast<int>(params[2]);
	const int data = static_cast<int>(params[3]);
	return withItems(static_cast<int>(params[1]), data, error, [&](auto &items)
	{
		const int result = withArrayData(items, id, data, access == ARRAY_DATA_REPLACE, error, callback);
		if (access != ARRAY_DATA_READ)
		{
			ensureItemAnyWorld(items, id, data);
		}
		return result;
	});
}

template<size_t N>
static int arrayDataSize(const std::bitset<N> &values)
{
	return static_cast<int>(values.count());
}

template<typename T>
static int arrayDataSize(const T &values)
{
	return static_cast<int>(values.size());
}

static int finishArrayData(const char *native, int error, int result)
{
	if (error < 0)
	{
		return result;
	}
	return reportError(native, error);
}

int Manipulation::getArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItemArrayData(params, ARRAY_DATA_READ, error, [&](const auto &values)
	{
		return Utility::convertContainerToArray(amx, params[4], params[5], values) != 0;
	});
	return finishArrayData("Streamer_GetArrayData", error, result);
}

int Manipulation::setArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItemArrayData(params, ARRAY_DATA_REPLACE, error, [&](auto &values)
	{
		return Utility::convertArrayToContainer(amx, params[4], params[5], values) != 0;
	});
	return finishArrayData("Streamer_SetArrayData", error, result);
}

int Manipulation::isInArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItemArrayData(params, ARRAY_DATA_READ, error, [&](const auto &values)
	{
		return Utility::isInContainer(values, static_cast<int>(params[4])) != 0;
	});
	return finishArrayData("Streamer_IsInArrayData", error, result);
}

int Manipulation::appendArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItemArrayData(params, ARRAY_DATA_MODIFY, error, [&](auto &values)
	{
		return Utility::addToContainer(values, static_cast<int>(params[4])) != 0;
	});
	return finishArrayData("Streamer_AppendArrayData", error, result);
}

int Manipulation::removeArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItemArrayData(params, ARRAY_DATA_MODIFY, error, [&](auto &values)
	{
		return Utility::removeFromContainer(values, static_cast<int>(params[4])) != 0;
	});
	return finishArrayData("Streamer_RemoveArrayData", error, result);
}

int Manipulation::getArrayDataLength(AMX *amx, cell *params)
{
	int error = -1;
	const int data = static_cast<int>(params[3]);
	const int result = withItemArrayData(params, ARRAY_DATA_READ, error, [&](const auto &values)
	{
		const int size = arrayDataSize(values);
		if (size || data == ExtraId || data == PlayerId)
		{
			return size;
		}
		return -1;
	});
	return finishArrayData("Streamer_GetArrayDataLength", error, result);
}
