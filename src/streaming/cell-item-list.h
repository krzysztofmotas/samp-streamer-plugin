#ifndef STREAMING_CELL_ITEM_LIST_H
#define STREAMING_CELL_ITEM_LIST_H

#include <cstddef>
#include <limits>
#include <memory>
#include <vector>

namespace Streaming
{
	const std::size_t INVALID_CELL_INDEX = std::numeric_limits<std::size_t>::max();

	template<typename T>
	class CellItemList
	{
	public:
		void add(const std::shared_ptr<T> &item)
		{
			item->cellIndex = items.size();
			items.push_back(item);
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
				items[index]->cellIndex = index;
			}
			items.pop_back();
			item->cellIndex = INVALID_CELL_INDEX;
			return true;
		}

		inline bool empty() const
		{
			return items.empty();
		}

		inline const std::vector<std::shared_ptr<T> > &get() const
		{
			return items;
		}

	private:
		std::vector<std::shared_ptr<T> > items;
	};
}

#endif
