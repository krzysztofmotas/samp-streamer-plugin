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
#include "../utility.h"
#include "../profiler.h"

#include <fstream>

cell AMX_NATIVE_CALL Natives::Streamer_GetTickRate(AMX *amx, cell *params)
{
	return static_cast<cell>(core->getStreamer()->getTickRate());
}

cell AMX_NATIVE_CALL Natives::Streamer_SetTickRate(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return static_cast<cell>(core->getStreamer()->setTickRate(static_cast<std::size_t>(params[1])));
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleProfile(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Profiler::setEnabled(static_cast<int>(params[1]) != 0);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleProfile(AMX *amx, cell *params)
{
	return static_cast<cell>(Profiler::enabled);
}

cell AMX_NATIVE_CALL Natives::Streamer_ResetProfile(AMX *amx, cell *params)
{
	Profiler::reset();
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_DumpProfile(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const std::vector<std::string> lines = Profiler::buildReport();
	const std::string filename = Utility::convertNativeStringToString(amx, params[1]);
	if (filename.empty())
	{
		for (std::vector<std::string>::const_iterator l = lines.begin(); l != lines.end(); ++l)
		{
			core->getOmpCore()->printLn("%s", l->c_str());
		}
		return 1;
	}
	std::ofstream file(filename, std::ios::app);
	if (!file.good())
	{
		return 0;
	}
	for (std::vector<std::string>::const_iterator l = lines.begin(); l != lines.end(); ++l)
	{
		file << *l << '\n';
	}
	file << '\n';
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetPlayerTickRate(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	std::unordered_map<int, Player>::iterator p = core->getData()->players.find(static_cast<int>(params[1]));
	if (p != core->getData()->players.end())
	{
		return static_cast<cell>(p->second.tickRate);
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetPlayerTickRate(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	std::unordered_map<int, Player>::iterator p = core->getData()->players.find(static_cast<int>(params[1]));
	if (p != core->getData()->players.end())
	{
		p->second.tickRate = static_cast<std::size_t>(params[2]);
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleChunkStream(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	core->getItemStreamer()->setChunkStreamingEnabled(static_cast<int>(params[1]) != 0);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleChunkStream(AMX *amx, cell *params)
{
	return static_cast<cell>(core->getItemStreamer()->getChunkStreamingEnabled());
}

cell AMX_NATIVE_CALL Natives::Streamer_GetChunkTickRate(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return static_cast<cell>(Utility::getChunkTickRate(static_cast<std::size_t>(params[1]), static_cast<std::size_t>(params[2])));
}

cell AMX_NATIVE_CALL Natives::Streamer_SetChunkTickRate(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	return static_cast<cell>(Utility::setChunkTickRate(static_cast<int>(params[1]), static_cast<std::size_t>(params[2]), static_cast<std::size_t>(params[3])) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetChunkSize(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return static_cast<cell>(core->getItemStreamer()->getChunkSize(static_cast<std::size_t>(params[1])));
}

cell AMX_NATIVE_CALL Natives::Streamer_SetChunkSize(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return static_cast<cell>(core->getItemStreamer()->setChunkSize(static_cast<int>(params[1]), static_cast<std::size_t>(params[2])) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetMaterialChunkSize(AMX *amx, cell *params)
{
	return static_cast<cell>(core->getItemStreamer()->getMaterialChunkSize());
}

cell AMX_NATIVE_CALL Natives::Streamer_SetMaterialChunkSize(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	if (static_cast<int>(params[1]) <= 0)
	{
		return 0;
	}
	return static_cast<cell>(core->getItemStreamer()->setMaterialChunkSize(static_cast<std::size_t>(params[1])));
}

cell AMX_NATIVE_CALL Natives::Streamer_GetMaxItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return static_cast<cell>(core->getData()->getGlobalMaxItems(static_cast<std::size_t>(params[1])));
}

cell AMX_NATIVE_CALL Natives::Streamer_SetMaxItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return static_cast<cell>(core->getData()->setGlobalMaxItems(static_cast<int>(params[1]), static_cast<std::size_t>(params[2])) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetVisibleItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return static_cast<cell>(Utility::getMaxVisibleItems(static_cast<std::size_t>(params[1]), static_cast<int>(params[2])));
}

cell AMX_NATIVE_CALL Natives::Streamer_SetVisibleItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	return static_cast<cell>(Utility::setMaxVisibleItems(static_cast<int>(params[1]), static_cast<std::size_t>(params[2]), static_cast<int>(params[3])) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetRadiusMultiplier(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	float radiusMultiplier = Utility::getRadiusMultiplier(static_cast<std::size_t>(params[1]), static_cast<int>(params[3]));
	Utility::storeFloatInNative(amx, params[2], radiusMultiplier);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetRadiusMultiplier(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	return static_cast<cell>(Utility::setRadiusMultiplier(static_cast<int>(params[1]), amx_ctof(params[2]), static_cast<int>(params[3])) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetTypePriority(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return Utility::convertContainerToArray(amx, params[1], params[2], core->getData()->typePriority);
}

cell AMX_NATIVE_CALL Natives::Streamer_SetTypePriority(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	return Utility::convertArrayToContainer(amx, params[1], params[2], core->getData()->typePriority);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetCellDistance(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	float cellDistance = core->getGrid()->getCellDistance();
	Utility::storeFloatInNative(amx, params[1], cellDistance);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetCellDistance(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	core->getGrid()->setCellDistance(amx_ctof(params[1]) * amx_ctof(params[1]));
	core->getGrid()->rebuildGrid();
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_GetCellSize(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	float cellSize = core->getGrid()->getCellSize();
	Utility::storeFloatInNative(amx, params[1], cellSize);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_SetCellSize(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	core->getGrid()->setCellSize(amx_ctof(params[1]));
	core->getGrid()->rebuildGrid();
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleItemStatic(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[1]), static_cast<int>(params[2]));
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		if (static_cast<int>(params[3]))
		{
			if (item->comparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF && item->originalComparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
			{
				item->originalComparableStreamDistance = item->comparableStreamDistance;
				item->comparableStreamDistance = -1.0f;
			}
		}
		else
		{
			if (item->comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF && item->originalComparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF)
			{
				item->comparableStreamDistance = item->originalComparableStreamDistance;
				item->originalComparableStreamDistance = -1.0f;
			}
		}
		result = 1;
	});
	return Utility::finishItemLookup(lookup, "Streamer_ToggleItemStatic", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleItemStatic(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		result = static_cast<cell>(item->comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF && item->originalComparableStreamDistance > STREAMER_STATIC_DISTANCE_CUTOFF);
	});
	return Utility::finishItemLookup(lookup, "Streamer_IsToggleItemStatic", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleItemInvAreas(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	ScopedItemSummaryRefresh summaryRefresh(static_cast<int>(params[1]), static_cast<int>(params[2]));
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		item->inverseAreaChecking = static_cast<int>(params[3]) != 0;
		result = 1;
	});
	return Utility::finishItemLookup(lookup, "Streamer_ToggleItemInvAreas", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleItemInvAreas(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withStreamedItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		result = static_cast<cell>(item->inverseAreaChecking != 0);
	});
	return Utility::finishItemLookup(lookup, "Streamer_IsToggleItemInvAreas", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleItemCallbacks(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	cell result = 0;
	const Utility::ItemLookup lookup = Utility::withCallbackItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		item->streamCallbacks = static_cast<int>(params[3]) != 0;
		result = 1;
	});
	return Utility::finishItemLookup(lookup, "Streamer_ToggleItemCallbacks", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleItemCallbacks(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	cell result = 1;
	const Utility::ItemLookup lookup = Utility::withCallbackItem(static_cast<int>(params[1]), static_cast<int>(params[2]), [&](auto &item)
	{
		result = static_cast<cell>(item->streamCallbacks != 0);
	});
	return Utility::finishItemLookup(lookup, "Streamer_IsToggleItemCallbacks", result);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleErrorCallback(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	core->getData()->errorCallbackEnabled = static_cast<int>(params[1]) != 0;
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleErrorCallback(AMX *amx, cell *params)
{
	return static_cast<cell>(core->getData()->errorCallbackEnabled != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_AmxUnloadDestroyItems(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	if (static_cast<int>(params[1]) != 0)
	{
		if (core->getData()->amxUnloadDestroyItems.find(amx) != core->getData()->amxUnloadDestroyItems.end())
		{
			return 0;
		}
		core->getData()->amxUnloadDestroyItems.insert(amx);
		return 1;
	}
	if (core->getData()->amxUnloadDestroyItems.find(amx) == core->getData()->amxUnloadDestroyItems.end())
	{
		return 0;
	}
	core->getData()->amxUnloadDestroyItems.erase(amx);
	return 1;
}
