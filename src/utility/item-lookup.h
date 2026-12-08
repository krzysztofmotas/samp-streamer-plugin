#ifndef UTILITY_ITEM_LOOKUP_H
#define UTILITY_ITEM_LOOKUP_H

#include "../core.h"

namespace Utility
{
	enum ItemLookup
	{
		ITEM_FOUND,
		ITEM_MISSING,
		ITEM_INVALID_TYPE
	};

	template<int Type> struct ItemContainer;
	template<> struct ItemContainer<STREAMER_TYPE_OBJECT> { static std::unordered_map<int, Item::SharedObject> &get() { return core->getData()->objects; } };
	template<> struct ItemContainer<STREAMER_TYPE_PICKUP> { static std::unordered_map<int, Item::SharedPickup> &get() { return core->getData()->pickups; } };
	template<> struct ItemContainer<STREAMER_TYPE_CP> { static std::unordered_map<int, Item::SharedCheckpoint> &get() { return core->getData()->checkpoints; } };
	template<> struct ItemContainer<STREAMER_TYPE_RACE_CP> { static std::unordered_map<int, Item::SharedRaceCheckpoint> &get() { return core->getData()->raceCheckpoints; } };
	template<> struct ItemContainer<STREAMER_TYPE_MAP_ICON> { static std::unordered_map<int, Item::SharedMapIcon> &get() { return core->getData()->mapIcons; } };
	template<> struct ItemContainer<STREAMER_TYPE_3D_TEXT_LABEL> { static std::unordered_map<int, Item::SharedTextLabel> &get() { return core->getData()->textLabels; } };
	template<> struct ItemContainer<STREAMER_TYPE_AREA> { static std::unordered_map<int, Item::SharedArea> &get() { return core->getData()->areas; } };
	template<> struct ItemContainer<STREAMER_TYPE_ACTOR> { static std::unordered_map<int, Item::SharedActor> &get() { return core->getData()->actors; } };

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
