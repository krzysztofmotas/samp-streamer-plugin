#include "../main.h"

#include "attachment-cache.h"
#include "../core.h"

void Streaming::AttachmentCache::reset()
{
	if (++stamp == 0)
	{
		players.clear();
		vehicles.clear();
		drivenVehicles.clear();
		driversStamp = 0;
		stamp = 1;
	}
}

Streaming::AttachmentCache::Entry *Streaming::AttachmentCache::findEntry(std::vector<Entry> &entries, int id)
{
	if (id < 0)
	{
		return nullptr;
	}
	if (static_cast<std::size_t>(id) >= entries.size())
	{
		entries.resize(static_cast<std::size_t>(id) + 1);
	}
	return &entries[id];
}

bool Streaming::AttachmentCache::getPlayerPosition(int playerid, Eigen::Vector3f &position, int &worldid)
{
	Entry *entry = findEntry(players, playerid);
	if (!entry)
	{
		worldid = ompgdk::GetPlayerVirtualWorld(playerid);
		return ompgdk::GetPlayerPos(playerid, &position[0], &position[1], &position[2]);
	}
	if (entry->stamp != stamp)
	{
		entry->stamp = stamp;
		entry->valid = ompgdk::GetPlayerPos(playerid, &entry->position[0], &entry->position[1], &entry->position[2]);
		entry->worldid = ompgdk::GetPlayerVirtualWorld(playerid);
	}
	worldid = entry->worldid;
	if (entry->valid)
	{
		position = entry->position;
	}
	return entry->valid;
}

bool Streaming::AttachmentCache::getVehiclePosition(int vehicleid, Eigen::Vector3f &position, int &worldid)
{
	Entry *entry = findEntry(vehicles, vehicleid);
	if (!entry)
	{
		worldid = ompgdk::GetVehicleVirtualWorld(vehicleid);
		return ompgdk::GetVehiclePos(vehicleid, &position[0], &position[1], &position[2]);
	}
	if (entry->stamp != stamp)
	{
		entry->stamp = stamp;
		entry->valid = ompgdk::GetVehiclePos(vehicleid, &entry->position[0], &entry->position[1], &entry->position[2]);
		entry->worldid = ompgdk::GetVehicleVirtualWorld(vehicleid);
	}
	worldid = entry->worldid;
	if (entry->valid)
	{
		position = entry->position;
	}
	return entry->valid;
}

bool Streaming::AttachmentCache::isVehicleDriven(int vehicleid)
{
	if (driversStamp != stamp)
	{
		driversStamp = stamp;
		for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
		{
			if (ompgdk::GetPlayerState(p->first) == PlayerState::PlayerState_Driver)
			{
				const int drivenVehicle = ompgdk::GetPlayerVehicleID(p->first);
				if (drivenVehicle >= 0)
				{
					if (static_cast<std::size_t>(drivenVehicle) >= drivenVehicles.size())
					{
						drivenVehicles.resize(static_cast<std::size_t>(drivenVehicle) + 1, 0);
					}
					drivenVehicles[drivenVehicle] = stamp;
				}
			}
		}
	}
	return vehicleid >= 0 && static_cast<std::size_t>(vehicleid) < drivenVehicles.size() && drivenVehicles[vehicleid] == stamp;
}
