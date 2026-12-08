#ifndef STREAMING_CELL_ITEM_LIST_H
#define STREAMING_CELL_ITEM_LIST_H

#include <Eigen/Core>

#include <cstddef>
#include <limits>
#include <memory>
#include <vector>

namespace Streaming
{
	const std::size_t INVALID_CELL_INDEX = std::numeric_limits<std::size_t>::max();

	struct CellItemSummary
	{
		enum Flags
		{
			SUMMARY_COMPLETE = 1 << 0,
			SUMMARY_ANY_WORLD = 1 << 1,
			SUMMARY_ANY_INTERIOR = 1 << 2
		};

		CellItemSummary() : comparableStreamDistance(0.0f), id(0), priority(0), worldId(0), interiorId(0), flags(0) {}

		Eigen::Vector3f position;
		float comparableStreamDistance;
		int id;
		int priority;
		int worldId;
		int interiorId;
		int flags;
	};

	template<typename T>
	class CellItemList
	{
	public:
		void add(const std::shared_ptr<T> &item, const CellItemSummary &summary = CellItemSummary())
		{
			item->cellIndex = items.size();
			items.push_back(item);
			summaries.push_back(summary);
		}

		bool remove(const std::shared_ptr<T> &item)
		{
			const std::size_t index = item->cellIndex;
			if (index >= items.size() || items[index] != item)
			{
				return false;
			}
			if (index != items.size() - 1)
			{
				items[index] = std::move(items.back());
				summaries[index] = summaries.back();
				items[index]->cellIndex = index;
			}
			items.pop_back();
			summaries.pop_back();
			item->cellIndex = INVALID_CELL_INDEX;
			return true;
		}

		bool updateSummary(const std::shared_ptr<T> &item, const CellItemSummary &summary)
		{
			const std::size_t index = item->cellIndex;
			if (index >= items.size() || items[index] != item)
			{
				return false;
			}
			summaries[index] = summary;
			return true;
		}

		inline bool empty() const
		{
			return items.empty();
		}

		inline std::size_t size() const
		{
			return items.size();
		}

		inline const std::vector<std::shared_ptr<T> > &get() const
		{
			return items;
		}

		inline const std::shared_ptr<T> &getItem(std::size_t index) const
		{
			return items[index];
		}

		inline const CellItemSummary &getSummary(std::size_t index) const
		{
			return summaries[index];
		}

	private:
		std::vector<std::shared_ptr<T> > items;
		std::vector<CellItemSummary> summaries;
	};
}

#endif
