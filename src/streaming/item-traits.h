#ifndef STREAMING_ITEM_TRAITS_H
#define STREAMING_ITEM_TRAITS_H

#include "../core.h"

#include <limits>

namespace Streaming
{
	struct MapIconTraits
	{
		typedef Item::MapIcon ItemType;
		typedef Item::SharedMapIcon SharedItem;

		static const int type = STREAMER_TYPE_MAP_ICON;

		static inline const std::vector<SharedItem> &cellItems(const Cell &cell) { return cell.mapIconList.get(); }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->mapIcons; }
		static inline int id(const ItemType &item) { return item.mapIconId; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.worlds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalMapIcons; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredMapIcons; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingMapIcons; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedMapIcons; }

		static inline float distance(const Eigen::Vector3f &position, const ItemType &item)
		{
			return static_cast<float>(boost::geometry::comparable_distance(position, Eigen::Vector3f(item.position + item.positionOffset)));
		}
	};

	struct ObjectTraits
	{
		typedef Item::Object ItemType;
		typedef Item::SharedObject SharedItem;

		static const int type = STREAMER_TYPE_OBJECT;

		static inline const std::vector<SharedItem> &cellItems(const Cell &cell) { return cell.objectList.get(); }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->objects; }
		static inline int id(const ItemType &item) { return item.objectId; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.attach ? item.attach->worlds : item.worlds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalObjects; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredObjects; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingObjects; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedObjects; }

		static inline float distance(const Eigen::Vector3f &position, const ItemType &item)
		{
			if (item.attach)
			{
				return static_cast<float>(boost::geometry::comparable_distance(position, item.attach->position)) + std::numeric_limits<float>::epsilon();
			}
			return static_cast<float>(boost::geometry::comparable_distance(position, Eigen::Vector3f(item.position + item.positionOffset)));
		}
	};

	struct TextLabelTraits
	{
		typedef Item::TextLabel ItemType;
		typedef Item::SharedTextLabel SharedItem;

		static const int type = STREAMER_TYPE_3D_TEXT_LABEL;

		static inline const std::vector<SharedItem> &cellItems(const Cell &cell) { return cell.textLabelList.get(); }
		static inline std::unordered_map<int, SharedItem> &items() { return core->getData()->textLabels; }
		static inline int id(const ItemType &item) { return item.textLabelId; }
		static inline const std::unordered_set<int> &worlds(const ItemType &item) { return item.attach ? item.attach->worlds : item.worlds; }
		static inline std::unordered_map<int, int> &internalItems(Player &player) { return player.internalTextLabels; }
		static inline Item::Bimap<SharedItem>::Type &discoveredItems(Player &player) { return player.discoveredTextLabels; }
		static inline ExistingItems &existingItems(Player &player) { return player.existingTextLabels; }
		static inline std::unordered_set<int> &removedItems(Player &player) { return player.removedTextLabels; }

		static inline float distance(const Eigen::Vector3f &position, const ItemType &item)
		{
			if (item.attach)
			{
				return static_cast<float>(boost::geometry::comparable_distance(position, item.attach->position));
			}
			return static_cast<float>(boost::geometry::comparable_distance(position, Eigen::Vector3f(item.position + item.positionOffset)));
		}
	};
}

#endif
