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

#include "main.h"

#include "item-streamer.h"
#include "core.h"
#include "profiler.h"
#include "streaming/conditions.h"
#include "streaming/item-traits.h"

ItemStreamer::ItemStreamer()
{
	chunkSize[STREAMER_TYPE_OBJECT] = 100;
	chunkSize[STREAMER_TYPE_MAP_ICON] = 100;
	chunkSize[STREAMER_TYPE_3D_TEXT_LABEL] = 100;
	materialChunkSize = 200;
	chunkStreamingEnabled = false;
}

bool ItemStreamer::isChunkStreamedType(int type)
{
	return type == STREAMER_TYPE_OBJECT || type == STREAMER_TYPE_MAP_ICON || type == STREAMER_TYPE_3D_TEXT_LABEL;
}

std::size_t ItemStreamer::getChunkSize(int type)
{
	return isChunkStreamedType(type) ? chunkSize[type] : 0;
}

bool ItemStreamer::setChunkSize(int type, std::size_t value)
{
	if (value == 0 || !isChunkStreamedType(type))
	{
		return false;
	}
	chunkSize[type] = value;
	return true;
}

template<typename Traits>
void ItemStreamer::discoverItems(Player &player, const std::vector<SharedCell> &cells)
{
	Profiler::Scope profilerScope(Traits::discoverSection);
	typename Item::Bimap<typename Traits::SharedItem>::Type &discoveredItems = Traits::discoveredItems(player);
	Streaming::ExistingItems &existingItems = Traits::existingItems(player);
	std::unordered_map<int, int> &internalItems = Traits::internalItems(player);
	std::unordered_set<int> &removedItems = Traits::removedItems(player);
	const Streaming::StreamedIds &streamedIds = Traits::streamedIds(player);
	const float radiusMultiplier = player.radiusMultipliers[Traits::type];
	discoveredItems.clear();
	existingItems.clear();
	for (std::vector<SharedCell>::const_iterator c = cells.begin(); c != cells.end(); ++c)
	{
		const Streaming::CellItemList<typename Traits::ItemType> &cellItems = Traits::cellItems(**c);
		const std::size_t count = cellItems.size();
		for (std::size_t i = 0; i < count; ++i)
		{
			const Streaming::CellItemSummary &summary = cellItems.getSummary(i);
			float distance = 0.0f;
			if (summary.flags & Streaming::CellItemSummary::SUMMARY_COMPLETE)
			{
				if (summary.comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
				{
					distance = std::numeric_limits<float>::infinity() * -1.0f;
				}
				else
				{
					distance = static_cast<float>(boost::geometry::comparable_distance(player.position, summary.position));
				}
				if (!(distance < (summary.comparableStreamDistance * radiusMultiplier)))
				{
					continue;
				}
				if (!(summary.flags & Streaming::CellItemSummary::SUMMARY_ANY_INTERIOR) && summary.interiorId != player.interiorId)
				{
					continue;
				}
				if (!(summary.flags & Streaming::CellItemSummary::SUMMARY_ANY_WORLD) && summary.worldId != player.worldId)
				{
					continue;
				}
			}
			else if (!Streaming::isItemInStreamRange<Traits>(player, *cellItems.getItem(i), radiusMultiplier, distance))
			{
				continue;
			}
			if (!streamedIds.test(summary.id))
			{
				discoveredItems.insert(typename Item::Bimap<typename Traits::SharedItem>::Type::value_type(std::make_tuple(summary.priority, distance), std::make_tuple(summary.id, cellItems.getItem(i))));
			}
			else
			{
				if (!removedItems.empty())
				{
					removedItems.erase(summary.id);
				}
				existingItems.add(summary.priority, distance, summary.id);
			}
		}
	}
	if (existingItems.size() != internalItems.size())
	{
		streamedItemIds.clear();
		for (std::vector<Streaming::ExistingItem>::const_iterator e = existingItems.get().begin(); e != existingItems.get().end(); ++e)
		{
			streamedItemIds.push_back(e->id);
		}
		std::sort(streamedItemIds.begin(), streamedItemIds.end());
		for (std::unordered_map<int, int>::const_iterator i = internalItems.begin(); i != internalItems.end(); ++i)
		{
			if (std::binary_search(streamedItemIds.begin(), streamedItemIds.end(), i->first))
			{
				continue;
			}
			typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator item = Traits::items().find(i->first);
			if (item == Traits::items().end())
			{
				continue;
			}
			float distance = 0.0f;
			if (Streaming::isItemInStreamRange<Traits>(player, *item->second, radiusMultiplier, distance))
			{
				removedItems.erase(i->first);
				existingItems.add(item->second->priority, distance, i->first);
			}
			else
			{
				removedItems.insert(i->first);
			}
		}
	}
	if (!discoveredItems.empty() || !removedItems.empty())
	{
		player.processingChunks.set(Traits::type);
	}
}

template<typename Traits>
void ItemStreamer::destroyItem(Player &player, std::unordered_map<int, int>::iterator internalItem)
{
	const int itemId = internalItem->first;
	Traits::destroy(player, internalItem);
	typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator item = Traits::items().find(itemId);
	if (item != Traits::items().end() && item->second->streamCallbacks)
	{
		core->getStreamer()->streamOutCallbacks.push_back(std::make_tuple(Traits::type, itemId, player.playerId));
	}
}

template<typename Traits>
void ItemStreamer::streamItems(Player &player, Streaming::StreamMode mode)
{
	const bool automatic = mode == Streaming::STREAM_MODE_AUTOMATIC;
	const bool paced = mode != Streaming::STREAM_MODE_IMMEDIATE;
	Profiler::Scope profilerScope(Traits::streamSection);
	NetworkPacer *pacer = core->getNetworkPacer();
	typename Item::Bimap<typename Traits::SharedItem>::Type &discoveredItems = Traits::discoveredItems(player);
	Streaming::ExistingItems &existingItems = Traits::existingItems(player);
	std::unordered_map<int, int> &internalItems = Traits::internalItems(player);
	std::unordered_set<int> &removedItems = Traits::removedItems(player);
	if (!automatic || ++player.chunkTickCount[Traits::type] >= player.chunkTickRate[Traits::type])
	{
		std::size_t chunkCount = 0;
		std::unordered_set<int>::iterator r = removedItems.begin();
		while (r != removedItems.end())
		{
			if (paced && (!pacer->canSend(player, automatic) || (automatic && ++chunkCount > chunkSize[Traits::type])))
			{
				break;
			}
			std::unordered_map<int, int>::iterator i = internalItems.find(*r);
			if (i != internalItems.end())
			{
				destroyItem<Traits>(player, i);
			}
			r = removedItems.erase(r);
		}
		if (removedItems.empty())
		{
			bool visibleLimitReached = false;
			typename Traits::StreamState state(materialChunkSize);
			typename Item::Bimap<typename Traits::SharedItem>::Type::left_iterator d = discoveredItems.left.begin();
			while (d != discoveredItems.left.end())
			{
				if (paced && (!pacer->canSend(player, automatic) || (automatic && ++chunkCount > chunkSize[Traits::type])))
				{
					break;
				}
				const typename Traits::SharedItem &item = std::get<1>(d->second);
				if (internalItems.find(Traits::id(*item)) != internalItems.end())
				{
					d = discoveredItems.left.erase(d);
					continue;
				}
				if (Traits::deferFarItemsOnManualUpdate && mode == Streaming::STREAM_MODE_MANUAL && pacer->getEnabled() && !pacer->isInstantStreamDistance(std::get<1>(d->first)))
				{
					++d;
					continue;
				}
				const Streaming::StreamDecision decision = Traits::prepare(player, *item, automatic, state);
				if (decision == Streaming::STREAM_DROP)
				{
					d = discoveredItems.left.erase(d);
					continue;
				}
				if (decision == Streaming::STREAM_STOP)
				{
					break;
				}
				if (internalItems.size() >= Traits::evictionLimit(player))
				{
					const Streaming::ExistingItem *e = existingItems.worst();
					if (e && (e->priority < std::get<0>(d->first) || (e->distance > STREAMER_STATIC_DISTANCE_CUTOFF && std::get<1>(d->first) < e->distance)))
					{
						std::unordered_map<int, int>::iterator j = internalItems.find(e->id);
						if (j != internalItems.end())
						{
							destroyItem<Traits>(player, j);
						}
						existingItems.removeWorst();
					}
				}
				if (internalItems.size() >= Traits::visibleLimit(player) || !Traits::create(player, item, state))
				{
					visibleLimitReached = true;
					break;
				}
				if (item->streamCallbacks)
				{
					core->getStreamer()->streamInCallbacks.push_back(std::make_tuple(Traits::type, Traits::id(*item), player.playerId));
				}
				d = discoveredItems.left.erase(d);
			}
			if (visibleLimitReached)
			{
				Traits::onVisibleLimitReached(player);
				discoveredItems.clear();
			}
		}
		player.chunkTickCount[Traits::type] = 0;
	}
	if (discoveredItems.empty() && removedItems.empty())
	{
		existingItems.clear();
		player.processingChunks.reset(Traits::type);
	}
}

template<typename Traits>
void ItemStreamer::streamPendingItems(Player &player, Streaming::StreamMode mode)
{
	if (player.processingChunks[Traits::type])
	{
		streamItems<Traits>(player, mode);
	}
}

void ItemStreamer::performPlayerChunkUpdate(Player &player, bool automatic)
{
	Profiler::Scope profilerScope(Profiler::SECTION_CHUNK_UPDATE);
	const Streaming::StreamMode mode = automatic ? Streaming::STREAM_MODE_AUTOMATIC : Streaming::STREAM_MODE_MANUAL;
	if (automatic && core->getNetworkPacer()->getEnabled())
	{
		core->getNetworkPacer()->refill(player);
	}
	for (std::vector<int>::const_iterator t = core->getData()->typePriority.begin(); t != core->getData()->typePriority.end(); ++t)
	{
		switch (*t)
		{
			case STREAMER_TYPE_OBJECT:
			{
				streamPendingItems<Streaming::ObjectTraits>(player, mode);
				break;
			}
			case STREAMER_TYPE_MAP_ICON:
			{
				streamPendingItems<Streaming::MapIconTraits>(player, mode);
				break;
			}
			case STREAMER_TYPE_3D_TEXT_LABEL:
			{
				streamPendingItems<Streaming::TextLabelTraits>(player, mode);
				break;
			}
		}
	}
}

template<typename Traits>
void ItemStreamer::updateItems(Player &player, const std::vector<SharedCell> &cells, bool immediate)
{
	discoverItems<Traits>(player, cells);
	if (immediate)
	{
		streamItems<Traits>(player, Streaming::STREAM_MODE_IMMEDIATE);
	}
}

template void ItemStreamer::updateItems<Streaming::MapIconTraits>(Player &player, const std::vector<SharedCell> &cells, bool immediate);
template void ItemStreamer::updateItems<Streaming::ObjectTraits>(Player &player, const std::vector<SharedCell> &cells, bool immediate);
template void ItemStreamer::updateItems<Streaming::PickupTraits>(Player &player, const std::vector<SharedCell> &cells, bool immediate);
template void ItemStreamer::updateItems<Streaming::TextLabelTraits>(Player &player, const std::vector<SharedCell> &cells, bool immediate);
