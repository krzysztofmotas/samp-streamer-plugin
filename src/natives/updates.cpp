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
#include "../utility.h"
#include "../utility/item-lookup.h"
#include "../streaming/item-traits.h"

static void setUpdateWorldAndInterior(Player &player, int worldId, int interiorId)
{
	player.worldId = worldId >= 0 ? worldId : ompgdk::GetPlayerVirtualWorld(player.playerId);
	player.interiorId = interiorId >= 0 ? interiorId : ompgdk::GetPlayerInterior(player.playerId);
}

cell AMX_NATIVE_CALL Natives::Streamer_ProcessActiveItems(AMX *amx, cell *params)
{
	core->getStreamer()->processActiveItems();
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleIdleUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	p->updateWhenIdle = static_cast<int>(params[2]) != 0;
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleIdleUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	return static_cast<cell>(p->updateWhenIdle != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleCameraUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	p->updateUsingCameraPosition = static_cast<int>(params[2]) != 0;
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleCameraUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	return static_cast<cell>(p->updateUsingCameraPosition != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_ToggleItemUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p || !isValidStreamerType(static_cast<int>(params[2])))
	{
		return 0;
	}
	p->enabledItems.set(static_cast<size_t>(params[2]), params[3] != 0);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_IsToggleItemUpdate(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p || !isValidStreamerType(static_cast<int>(params[2])))
	{
		return 0;
	}
	return static_cast<cell>(p->enabledItems.test(params[2]) != 0);
}

cell AMX_NATIVE_CALL Natives::Streamer_GetLastUpdateTime(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Utility::storeFloatInNative(amx, params[1], core->getStreamer()->getLastUpdateTime());
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_Update(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	setUpdateWorldAndInterior(*p, -1, -1);
	Utility::readPlayerStreamPosition(*p);
	core->getStreamer()->startManualUpdate(*p, static_cast<int>(params[2]));
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_UpdateEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(9);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	int type = static_cast<int>(params[7]), compensatedTime = static_cast<int>(params[8]);
	bool freezePlayer = static_cast<int>(params[9]) != 0;
	p->position = Utility::readVector3(params, 2);
	setUpdateWorldAndInterior(*p, static_cast<int>(params[5]), static_cast<int>(params[6]));
	if (compensatedTime >= 0)
	{
		ompgdk::SetPlayerPos(p->playerId, p->position[0], p->position[1], p->position[2]);
		if (freezePlayer)
		{
			ompgdk::TogglePlayerControllable(p->playerId, false);
		}
		p->delayedUpdate = true;
		p->delayedUpdateType = type;
		p->delayedUpdateTime = std::chrono::steady_clock::now() + std::chrono::milliseconds(compensatedTime);
		p->delayedUpdateFreeze = freezePlayer;
	}
	core->getStreamer()->startManualUpdate(*p, type);
	return 1;
}

cell AMX_NATIVE_CALL Natives::Streamer_QueueObjectDiscovery(AMX *amx, cell *params)
{
	// Fills discoveredObjects for the given position without streaming anything immediately.
	// Subsequent automatic ticks pick up processingChunks and stream in chunks (automatic=true, chunkSize respected).
	// Use with Streamer_ToggleItemUpdate(playerid, STREAMER_TYPE_OBJECT, false) to prevent the next
	// automatic tick from overwriting discoveredObjects with the player's real position.
	CHECK_PARAMS(6);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	if (!core->getItemStreamer()->getChunkStreamingEnabled())
	{
		Utility::logError("Streamer_QueueObjectDiscovery: Chunk streaming is not enabled.");
		return 0;
	}
	if (p->enabledItems[STREAMER_TYPE_OBJECT])
	{
		Utility::logError("Streamer_QueueObjectDiscovery: Object item update is enabled - call Streamer_ToggleItemUpdate(playerid, STREAMER_TYPE_OBJECT, false) first or the next automatic tick will overwrite the discovery queue.");
	}
	Eigen::Vector3f savedPosition = p->position;
	int savedWorldId = p->worldId;
	int savedInteriorId = p->interiorId;
	p->position = Utility::readVector3(params, 2);
	setUpdateWorldAndInterior(*p, static_cast<int>(params[5]), static_cast<int>(params[6]));
	p->removedObjects.clear();
	p->processingChunks.reset(STREAMER_TYPE_OBJECT);
	core->getStreamer()->processActiveItems();
	std::vector<SharedCell> cells;
	core->getGrid()->findAllCellsForPlayer(*p, cells);
	if (!cells.empty())
	{
		core->getItemStreamer()->updateItems<Streaming::ObjectTraits>(*p, cells, false);
	}
	p->position = savedPosition;
	p->worldId = savedWorldId;
	p->interiorId = savedInteriorId;
	return 1;
}
