#ifndef STREAMING_ITEM_TRAITS_H
#define STREAMING_ITEM_TRAITS_H

#include "../core.h"
#include "../profiler.h"
#include "stream-mode.h"

#include <cstddef>
#include <limits>

namespace Streaming
{
	enum StreamDecision
	{
		STREAM_PROCEED,
		STREAM_DROP,
		STREAM_STOP
	};

	struct NoStreamState
	{
		explicit NoStreamState(std::size_t) {}
	};

	template<typename T>
	inline float getStaticItemDistance(const Eigen::Vector3f &position, const T &item)
	{
		return static_cast<float>(boost::geometry::comparable_distance(position, Eigen::Vector3f(item.position + item.positionOffset)));
	}

	template<typename T>
	inline Eigen::Vector2f getStaticItemGridPosition(const T &item)
	{
		return Eigen::Vector2f(item.position[0], item.position[1]);
	}

	template<typename T>
	inline Eigen::Vector2f getAttachableItemGridPosition(const T &item)
	{
		if (item.attach)
		{
			return Eigen::Vector2f(item.attach->position[0], item.attach->position[1]);
		}
		return getStaticItemGridPosition(item);
	}

	struct ActorTraits
	{
		typedef Item::Actor ItemType;
		typedef Item::SharedActor SharedItem;

		static const bool summarized = false;
		static const int type = STREAMER_TYPE_ACTOR;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.actors; }
		static inline int id(const ItemType &item) { return item.actorId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getStaticItemGridPosition(item); }
		static inline void onRemovedFromGrid(const SharedItem &) {}
	};

	struct CheckpointTraits
	{
		typedef Item::Checkpoint ItemType;
		typedef Item::SharedCheckpoint SharedItem;

		static const bool summarized = false;
		static const int type = STREAMER_TYPE_CP;
		static const Profiler::Section processSection = Profiler::SECTION_CHECKPOINTS;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.checkpoints; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->checkpoints; }
		static inline int id(const ItemType &item) { return item.checkpointId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getStaticItemGridPosition(item); }
		static inline void onRemovedFromGrid(const SharedItem &) {}
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.worlds; }
		static inline float distance(const Eigen::Vector3f &position, const ItemType &item) { return getStaticItemDistance(position, item); }
		static inline int &visibleItem(Player &player) { return player.visibleCheckpoint; }
		static inline int &delayedItem(Player &player) { return player.delayedCheckpoint; }

		static inline void show(const Player &player, const ItemType &item)
		{
			ompgdk::SetPlayerCheckpoint(player.playerId, item.position[0], item.position[1], item.position[2], item.size);
		}

		static inline void hide(Player &player)
		{
			ompgdk::DisablePlayerCheckpoint(player.playerId);
			player.activeCheckpoint = 0;
		}
	};

	struct MapIconTraits
	{
		typedef Item::MapIcon ItemType;
		typedef Item::SharedMapIcon SharedItem;

		static const bool summarized = true;
		static const int type = STREAMER_TYPE_MAP_ICON;
		static const Profiler::Section discoverSection = Profiler::SECTION_CHUNK_DISCOVER_MAP_ICONS;
		static const Profiler::Section streamSection = Profiler::SECTION_CHUNK_STREAM_MAP_ICONS;
		static const bool deferFarItemsOnManualUpdate = false;
		typedef NoStreamState StreamState;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.mapIcons; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->mapIcons; }
		static inline int id(const ItemType &item) { return item.mapIconId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getStaticItemGridPosition(item); }
		static inline void onRemovedFromGrid(const SharedItem &) {}
		static inline bool hasDynamicPosition(const ItemType &) { return false; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.worlds; }
		static inline float distance(const Eigen::Vector3f &position, const ItemType &item) { return getStaticItemDistance(position, item); }
		static inline StreamedIds &streamedIds(Player &player) { return player.streamedMapIconIds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalMapIcons; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredMapIcons; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingMapIcons; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedMapIcons; }
		static inline std::size_t evictionLimit(const Player &player) { return player.maxVisibleMapIcons; }
		static inline std::size_t visibleLimit(const Player &player) { return player.maxVisibleMapIcons; }
		static inline void onVisibleLimitReached(Player &) {}
		static inline StreamDecision prepare(const Player &, const ItemType &, bool, StreamState &) { return STREAM_PROCEED; }
		static void destroy(Player &player, std::unordered_map<int, int>::iterator internalItem);
		static bool create(Player &player, const SharedItem &item, StreamState &state);
		static void recreate(Player &player, std::unordered_map<int, int>::iterator internalItem, const SharedItem &item);
	};

	struct ObjectMaterialCost
	{
		int bytes;
		float work;
		int messages;
	};

	struct ObjectTraits
	{
		typedef Item::Object ItemType;
		typedef Item::SharedObject SharedItem;

		static const bool summarized = true;
		static const int type = STREAMER_TYPE_OBJECT;
		static const Profiler::Section discoverSection = Profiler::SECTION_CHUNK_DISCOVER_OBJECTS;
		static const Profiler::Section streamSection = Profiler::SECTION_CHUNK_STREAM_OBJECTS;
		static const bool deferFarItemsOnManualUpdate = true;

		struct StreamState
		{
			explicit StreamState(std::size_t materialChunkSize) : materialChunkSize(materialChunkSize) {}

			std::size_t materialChunkSize;
			std::size_t materialCount = 0;
			std::size_t slotCount = 0;
			int internalBaseId = INVALID_STREAMER_ID;
		};

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.objects; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->objects; }
		static inline int id(const ItemType &item) { return item.objectId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getAttachableItemGridPosition(item); }
		static void onRemovedFromGrid(const SharedItem &item);
		static inline bool hasDynamicPosition(const ItemType &item) { return item.attach || item.move; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.attach ? item.attach->worlds : item.worlds; }
		static inline StreamedIds &streamedIds(Player &player) { return player.streamedObjectIds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalObjects; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredObjects; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingObjects; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedObjects; }
		static inline std::size_t evictionLimit(const Player &player) { return player.currentVisibleObjects; }
		static inline std::size_t visibleLimit(const Player &player) { return player.maxVisibleObjects; }
		static inline void onVisibleLimitReached(Player &player) { player.currentVisibleObjects = player.internalObjects.size(); }
		static StreamDecision prepare(const Player &player, const ItemType &item, bool automatic, StreamState &state);
		static void destroy(Player &player, std::unordered_map<int, int>::iterator internalItem);
		static bool create(Player &player, const SharedItem &item, StreamState &state);
		static void recreate(Player &player, std::unordered_map<int, int>::iterator internalItem, const SharedItem &item);
		static ObjectMaterialCost sendMaterials(Player &player, int internalId, const ItemType &item);

		static inline float distance(const Eigen::Vector3f &position, const ItemType &item)
		{
			if (item.attach)
			{
				return static_cast<float>(boost::geometry::comparable_distance(position, item.attach->position)) + std::numeric_limits<float>::epsilon();
			}
			return getStaticItemDistance(position, item);
		}
	};

	struct PickupTraits
	{
		typedef Item::Pickup ItemType;
		typedef Item::SharedPickup SharedItem;

		static const bool summarized = true;
		static const int type = STREAMER_TYPE_PICKUP;
		static const Profiler::Section discoverSection = Profiler::SECTION_PICKUPS;
		static const Profiler::Section streamSection = Profiler::SECTION_PICKUPS;
		static const bool deferFarItemsOnManualUpdate = false;
		typedef NoStreamState StreamState;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.pickups; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->pickups; }
		static inline int id(const ItemType &item) { return item.pickupId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getStaticItemGridPosition(item); }
		static inline void onRemovedFromGrid(const SharedItem &) {}
		static inline bool hasDynamicPosition(const ItemType &) { return false; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item)
		{
			static const std::unordered_set<int> anyWorld;
			return item.worlds.find(-1) != item.worlds.end() ? anyWorld : item.worlds;
		}
		static inline float distance(const Eigen::Vector3f &position, const ItemType &item) { return getStaticItemDistance(position, item); }
		static inline StreamedIds &streamedIds(Player &player) { return player.streamedPickupIds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalPickups; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredPickups; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingPickups; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedPickups; }
		static inline std::size_t evictionLimit(const Player &player) { return player.maxVisiblePickups; }
		static inline std::size_t visibleLimit(const Player &player) { return player.maxVisiblePickups; }
		static inline void onVisibleLimitReached(Player &) {}
		static inline StreamDecision prepare(const Player &, const ItemType &, bool, StreamState &) { return STREAM_PROCEED; }
		static void destroy(Player &player, std::unordered_map<int, int>::iterator internalItem);
		static bool create(Player &player, const SharedItem &item, StreamState &state);
	};

	struct RaceCheckpointTraits
	{
		typedef Item::RaceCheckpoint ItemType;
		typedef Item::SharedRaceCheckpoint SharedItem;

		static const bool summarized = false;
		static const int type = STREAMER_TYPE_RACE_CP;
		static const Profiler::Section processSection = Profiler::SECTION_RACE_CHECKPOINTS;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.raceCheckpoints; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->raceCheckpoints; }
		static inline int id(const ItemType &item) { return item.raceCheckpointId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getStaticItemGridPosition(item); }
		static inline void onRemovedFromGrid(const SharedItem &) {}
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.worlds; }
		static inline float distance(const Eigen::Vector3f &position, const ItemType &item) { return getStaticItemDistance(position, item); }
		static inline int &visibleItem(Player &player) { return player.visibleRaceCheckpoint; }
		static inline int &delayedItem(Player &player) { return player.delayedRaceCheckpoint; }

		static inline void show(const Player &player, const ItemType &item)
		{
			ompgdk::SetPlayerRaceCheckpoint(player.playerId, item.type, item.position[0], item.position[1], item.position[2], item.next[0], item.next[1], item.next[2], item.size);
		}

		static inline void hide(Player &player)
		{
			ompgdk::DisablePlayerRaceCheckpoint(player.playerId);
			player.activeRaceCheckpoint = 0;
		}
	};

	struct TextLabelTraits
	{
		typedef Item::TextLabel ItemType;
		typedef Item::SharedTextLabel SharedItem;

		static const bool summarized = true;
		static const int type = STREAMER_TYPE_3D_TEXT_LABEL;
		static const Profiler::Section discoverSection = Profiler::SECTION_CHUNK_DISCOVER_TEXT_LABELS;
		static const Profiler::Section streamSection = Profiler::SECTION_CHUNK_STREAM_TEXT_LABELS;
		static const bool deferFarItemsOnManualUpdate = true;
		typedef NoStreamState StreamState;

		static inline CellItemList<ItemType> &cellItems(Cell &cell) { return cell.textLabels; }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->textLabels; }
		static inline int id(const ItemType &item) { return item.textLabelId; }
		static inline Eigen::Vector2f gridPosition(const ItemType &item) { return getAttachableItemGridPosition(item); }
		static void onRemovedFromGrid(const SharedItem &item);
		static inline bool hasDynamicPosition(const ItemType &item) { return static_cast<bool>(item.attach); }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.attach ? item.attach->worlds : item.worlds; }
		static inline StreamedIds &streamedIds(Player &player) { return player.streamedTextLabelIds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalTextLabels; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredTextLabels; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingTextLabels; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedTextLabels; }
		static inline std::size_t evictionLimit(const Player &player) { return player.currentVisibleTextLabels; }
		static inline std::size_t visibleLimit(const Player &player) { return player.maxVisibleTextLabels; }
		static inline void onVisibleLimitReached(Player &player) { player.currentVisibleTextLabels = player.internalTextLabels.size(); }
		static inline StreamDecision prepare(const Player &, const ItemType &, bool, StreamState &) { return STREAM_PROCEED; }
		static void destroy(Player &player, std::unordered_map<int, int>::iterator internalItem);
		static bool create(Player &player, const SharedItem &item, StreamState &state);
		static void recreate(Player &player, std::unordered_map<int, int>::iterator internalItem, const SharedItem &item);

		static inline float distance(const Eigen::Vector3f &position, const ItemType &item)
		{
			if (item.attach)
			{
				return static_cast<float>(boost::geometry::comparable_distance(position, item.attach->position));
			}
			return getStaticItemDistance(position, item);
		}
	};
	template<typename Traits>
	inline CellItemSummary summarizeItem(const typename Traits::ItemType &item)
	{
		CellItemSummary summary;
		summary.position = item.position + item.positionOffset;
		summary.comparableStreamDistance = item.comparableStreamDistance;
		summary.id = Traits::id(item);
		summary.priority = item.priority;
		const std::unordered_set<int> &worlds = Traits::worlds(item);
		if (Traits::hasDynamicPosition(item) || !item.areas.empty() || !item.players.all() || worlds.size() > 1 || item.interiors.size() > 1)
		{
			return summary;
		}
		summary.flags = CellItemSummary::SUMMARY_COMPLETE;
		if (worlds.empty())
		{
			summary.flags |= CellItemSummary::SUMMARY_ANY_WORLD;
		}
		else
		{
			summary.worldId = *worlds.begin();
		}
		if (item.interiors.empty())
		{
			summary.flags |= CellItemSummary::SUMMARY_ANY_INTERIOR;
		}
		else
		{
			summary.interiorId = *item.interiors.begin();
		}
		return summary;
	}
	template<typename Traits>
	inline void recreateForViewers(const typename Traits::SharedItem &item)
	{
		const int itemId = Traits::id(*item);
		for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
		{
			std::unordered_map<int, int> &internalItems = Traits::internalItems(p->second);
			std::unordered_map<int, int>::iterator i = internalItems.find(itemId);
			if (i != internalItems.end())
			{
				Traits::recreate(p->second, i, item);
			}
		}
	}
}

#endif
