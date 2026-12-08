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
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		return getArrayDataForItem(items, amx, static_cast<int>(params[2]), static_cast<int>(params[3]), params[4], params[5], error);
	});
	return finishArrayData("Streamer_GetArrayData", error, result);
}

int Manipulation::setArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		const int set = setArrayDataForItem(items, amx, static_cast<int>(params[2]), static_cast<int>(params[3]), params[4], params[5], error);
		ensureItemAnyWorld(items, static_cast<int>(params[2]), static_cast<int>(params[3]));
		return set;
	});
	return finishArrayData("Streamer_SetArrayData", error, result);
}

int Manipulation::isInArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		return isInArrayDataForItem(items, static_cast<int>(params[2]), static_cast<int>(params[3]), static_cast<int>(params[4]), error);
	});
	return finishArrayData("Streamer_IsInArrayData", error, result);
}

int Manipulation::appendArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		return appendArrayDataForItem(items, static_cast<int>(params[2]), static_cast<int>(params[3]), static_cast<int>(params[4]), error);
	});
	return finishArrayData("Streamer_AppendArrayData", error, result);
}

int Manipulation::removeArrayData(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		const int removed = removeArrayDataForItem(items, static_cast<int>(params[2]), static_cast<int>(params[3]), static_cast<int>(params[4]), error);
		ensureItemAnyWorld(items, static_cast<int>(params[2]), static_cast<int>(params[3]));
		return removed;
	});
	return finishArrayData("Streamer_RemoveArrayData", error, result);
}

int Manipulation::getArrayDataLength(AMX *amx, cell *params)
{
	int error = -1;
	const int result = withItems(static_cast<int>(params[1]), static_cast<int>(params[3]), error, [&](auto &items)
	{
		return getArrayDataLengthForItem(items, static_cast<int>(params[2]), static_cast<int>(params[3]), error);
	});
	return finishArrayData("Streamer_GetArrayDataLength", error, result);
}
