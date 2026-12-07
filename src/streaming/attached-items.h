#ifndef STREAMING_ATTACHED_ITEMS_H
#define STREAMING_ATTACHED_ITEMS_H

#include "attachment-cache.h"

#include <Eigen/Core>

#include <cstddef>
#include <memory>
#include <unordered_set>
#include <vector>

namespace Streaming
{
	enum AttachParentType
	{
		ATTACH_PARENT_OTHER,
		ATTACH_PARENT_PLAYER,
		ATTACH_PARENT_VEHICLE
	};

	struct AttachParent
	{
		AttachParentType type;
		int id;
	};

	template<typename T>
	class AttachedItems
	{
	public:
		typedef std::shared_ptr<T> SharedItem;

		inline void insert(const SharedItem &item)
		{
			items.insert(item);
			dirty = true;
		}

		inline void erase(const SharedItem &item)
		{
			if (items.erase(item))
			{
				dirty = true;
			}
		}

		inline bool empty() const
		{
			return items.empty();
		}

		inline std::size_t size() const
		{
			return items.size();
		}

		template<typename Classify, typename UpdateFromParent, typename UpdateOther>
		void process(AttachmentCache &cache, Classify classify, UpdateFromParent updateFromParent, UpdateOther updateOther)
		{
			if (dirty)
			{
				rebuild(classify);
			}
			for (typename std::vector<SharedItem>::const_iterator i = others.begin(); i != others.end(); ++i)
			{
				updateOther(*i);
			}
			for (std::vector<int>::const_iterator p = usedPlayers.begin(); p != usedPlayers.end(); ++p)
			{
				Parent &parent = players[*p];
				Eigen::Vector3f position = parent.position;
				int worldId = 0;
				const bool valid = cache.getPlayerPosition(*p, position, worldId);
				updateGroup(parent, valid, position, worldId, updateFromParent);
			}
			for (std::vector<int>::const_iterator v = usedVehicles.begin(); v != usedVehicles.end(); ++v)
			{
				Parent &parent = vehicles[*v];
				Eigen::Vector3f position = parent.position;
				int worldId = 0;
				const bool valid = cache.getVehiclePosition(*v, position, worldId);
				updateGroup(parent, valid, position, worldId, updateFromParent);
			}
		}

	private:
		struct Parent
		{
			std::vector<SharedItem> items;
			Eigen::Vector3f position = Eigen::Vector3f::Zero();
			int worldId = 0;
			bool valid = false;
			bool known = false;
		};

		template<typename UpdateFromParent>
		static void updateGroup(Parent &parent, bool valid, const Eigen::Vector3f &position, int worldId, UpdateFromParent &updateFromParent)
		{
			if (parent.known && parent.valid == valid && parent.worldId == worldId && (!valid || parent.position == position))
			{
				return;
			}
			parent.known = true;
			parent.valid = valid;
			parent.worldId = worldId;
			if (valid)
			{
				parent.position = position;
			}
			for (typename std::vector<SharedItem>::const_iterator i = parent.items.begin(); i != parent.items.end(); ++i)
			{
				updateFromParent(*i, valid, position, worldId);
			}
		}

		static void addToGroup(std::vector<Parent> &parents, std::vector<int> &usedIds, int id, const SharedItem &item)
		{
			if (static_cast<std::size_t>(id) >= parents.size())
			{
				parents.resize(static_cast<std::size_t>(id) + 1);
			}
			if (parents[id].items.empty())
			{
				usedIds.push_back(id);
			}
			parents[id].items.push_back(item);
		}

		static void clearGroups(std::vector<Parent> &parents, std::vector<int> &usedIds)
		{
			for (std::vector<int>::const_iterator i = usedIds.begin(); i != usedIds.end(); ++i)
			{
				parents[*i].items.clear();
				parents[*i].known = false;
			}
			usedIds.clear();
		}

		template<typename Classify>
		void rebuild(Classify &classify)
		{
			clearGroups(players, usedPlayers);
			clearGroups(vehicles, usedVehicles);
			others.clear();
			for (typename std::unordered_set<SharedItem>::const_iterator i = items.begin(); i != items.end(); ++i)
			{
				const AttachParent parent = classify(**i);
				if (parent.type == ATTACH_PARENT_PLAYER && parent.id >= 0)
				{
					addToGroup(players, usedPlayers, parent.id, *i);
				}
				else if (parent.type == ATTACH_PARENT_VEHICLE && parent.id >= 0)
				{
					addToGroup(vehicles, usedVehicles, parent.id, *i);
				}
				else
				{
					others.push_back(*i);
				}
			}
			dirty = false;
		}

		std::unordered_set<SharedItem> items;
		std::vector<SharedItem> others;
		std::vector<Parent> players;
		std::vector<Parent> vehicles;
		std::vector<int> usedPlayers;
		std::vector<int> usedVehicles;
		bool dirty = true;
	};
}

#endif
