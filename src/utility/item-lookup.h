#ifndef UTILITY_ITEM_LOOKUP_H
#define UTILITY_ITEM_LOOKUP_H

#include "../core.h"
#include "misc.h"

namespace Utility
{
	enum ItemLookup
	{
		ITEM_FOUND,
		ITEM_MISSING,
		ITEM_INVALID_TYPE
	};

	template<int Type> struct ItemContainer;
	template<> struct ItemContainer<STREAMER_TYPE_OBJECT>
	{
		typedef Item::Object ItemType;
		typedef Item::SharedObject SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->objects; }
		static int &id(ItemType &item) { return item.objectId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addObject(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyObject(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_PICKUP>
	{
		typedef Item::Pickup ItemType;
		typedef Item::SharedPickup SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->pickups; }
		static int &id(ItemType &item) { return item.pickupId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addPickup(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyPickup(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_CP>
	{
		typedef Item::Checkpoint ItemType;
		typedef Item::SharedCheckpoint SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->checkpoints; }
		static int &id(ItemType &item) { return item.checkpointId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addCheckpoint(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyCheckpoint(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_RACE_CP>
	{
		typedef Item::RaceCheckpoint ItemType;
		typedef Item::SharedRaceCheckpoint SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->raceCheckpoints; }
		static int &id(ItemType &item) { return item.raceCheckpointId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addRaceCheckpoint(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyRaceCheckpoint(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_MAP_ICON>
	{
		typedef Item::MapIcon ItemType;
		typedef Item::SharedMapIcon SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->mapIcons; }
		static int &id(ItemType &item) { return item.mapIconId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addMapIcon(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyMapIcon(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_3D_TEXT_LABEL>
	{
		typedef Item::TextLabel ItemType;
		typedef Item::SharedTextLabel SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->textLabels; }
		static int &id(ItemType &item) { return item.textLabelId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addTextLabel(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyTextLabel(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_AREA>
	{
		typedef Item::Area ItemType;
		typedef Item::SharedArea SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->areas; }
		static int &id(ItemType &item) { return item.areaId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addArea(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyArea(item); }
	};

	template<> struct ItemContainer<STREAMER_TYPE_ACTOR>
	{
		typedef Item::Actor ItemType;
		typedef Item::SharedActor SharedItem;
		static std::unordered_map<int, SharedItem> &get() { return core->getData()->actors; }
		static int &id(ItemType &item) { return item.actorId; }
		static void addToGrid(const SharedItem &item) { core->getGrid()->addActor(item); }
		static void destroy(std::unordered_map<int, SharedItem>::iterator item) { destroyActor(item); }
	};


	template<int Type, typename F>
	inline bool lookupItemOfType(int type, int id, F &callback, ItemLookup &lookup)
	{
		if (type != Type)
		{
			return false;
		}
		auto &items = ItemContainer<Type>::get();
		auto item = items.find(id);
		if (item == items.end())
		{
			lookup = ITEM_MISSING;
			return true;
		}
		callback(item->second);
		lookup = ITEM_FOUND;
		return true;
	}

	template<int... Types, typename F>
	inline ItemLookup withItem(int type, int id, F &&callback)
	{
		ItemLookup lookup = ITEM_INVALID_TYPE;
		(lookupItemOfType<Types>(type, id, callback, lookup) || ...);
		return lookup;
	}

	template<typename F>
	inline ItemLookup withAnyItem(int type, int id, F &&callback)
	{
		return withItem<STREAMER_TYPE_OBJECT, STREAMER_TYPE_PICKUP, STREAMER_TYPE_CP, STREAMER_TYPE_RACE_CP, STREAMER_TYPE_MAP_ICON, STREAMER_TYPE_3D_TEXT_LABEL, STREAMER_TYPE_AREA, STREAMER_TYPE_ACTOR>(type, id, callback);
	}

	template<typename F>
	inline ItemLookup withStreamedItem(int type, int id, F &&callback)
	{
		return withItem<STREAMER_TYPE_OBJECT, STREAMER_TYPE_PICKUP, STREAMER_TYPE_CP, STREAMER_TYPE_RACE_CP, STREAMER_TYPE_MAP_ICON, STREAMER_TYPE_3D_TEXT_LABEL, STREAMER_TYPE_ACTOR>(type, id, callback);
	}

	template<typename F>
	inline ItemLookup withCallbackItem(int type, int id, F &&callback)
	{
		return withItem<STREAMER_TYPE_OBJECT, STREAMER_TYPE_PICKUP, STREAMER_TYPE_CP, STREAMER_TYPE_RACE_CP, STREAMER_TYPE_MAP_ICON, STREAMER_TYPE_3D_TEXT_LABEL>(type, id, callback);
	}

	template<typename F>
	inline void forEachViewer(std::unordered_map<int, int> Player::*internalItems, int itemId, F callback)
	{
		for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
		{
			std::unordered_map<int, int>::iterator i = (p->second.*internalItems).find(itemId);
			if (i != (p->second.*internalItems).end())
			{
				callback(p->second, i->second);
			}
		}
	}

	template<typename F>
	inline void forEachInternalActor(const Item::Actor &actor, F callback)
	{
		for (std::unordered_set<int>::const_iterator w = actor.worlds.begin(); w != actor.worlds.end(); ++w)
		{
			std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(actor.actorId, *w));
			if (i != core->getData()->internalActors.end())
			{
				callback(i->second, *w);
			}
		}
	}

	inline int findActorByInternalId(int internalId)
	{
		for (std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin(); i != core->getData()->internalActors.end(); ++i)
		{
			if (i->second == internalId)
			{
				return i->first.first;
			}
		}
		return INVALID_STREAMER_ID;
	}

	inline Player *findPlayer(int playerId)
	{
		std::unordered_map<int, Player>::iterator p = core->getData()->players.find(playerId);
		if (p == core->getData()->players.end())
		{
			return nullptr;
		}
		return &p->second;
	}

	template<int Type>
	inline const typename ItemContainer<Type>::SharedItem &findItem(int id)
	{
		static const typename ItemContainer<Type>::SharedItem missing;
		auto &items = ItemContainer<Type>::get();
		auto item = items.find(id);
		if (item == items.end())
		{
			return missing;
		}
		return item->second;
	}

	template<int Type>
	inline bool isValidItem(int id)
	{
		return ItemContainer<Type>::get().find(id) != ItemContainer<Type>::get().end();
	}

	template<int Type>
	inline bool destroyItem(int id)
	{
		auto &items = ItemContainer<Type>::get();
		auto item = items.find(id);
		if (item == items.end())
		{
			return false;
		}
		ItemContainer<Type>::destroy(item);
		return true;
	}

	template<int Type>
	inline bool canCreateItem()
	{
		return core->getData()->getGlobalMaxItems(Type) != ItemContainer<Type>::get().size();
	}

	template<int Type>
	inline typename ItemContainer<Type>::SharedItem newItem(AMX *amx)
	{
		const int id = ItemContainer<Type>::ItemType::identifier.get();
		typename ItemContainer<Type>::SharedItem item(new typename ItemContainer<Type>::ItemType);
		item->amx = amx;
		ItemContainer<Type>::id(*item) = id;
		return item;
	}

	template<int Type>
	inline cell registerItem(const typename ItemContainer<Type>::SharedItem &item)
	{
		const int id = ItemContainer<Type>::id(*item);
		ItemContainer<Type>::addToGrid(item);
		ItemContainer<Type>::get().insert(std::make_pair(id, item));
		return static_cast<cell>(id);
	}

	inline cell finishItemLookup(ItemLookup lookup, const char *native, cell result)
	{
		if (lookup == ITEM_INVALID_TYPE)
		{
			logError("%s: Invalid type specified.", native);
			return 0;
		}
		return result;
	}
}

#endif
