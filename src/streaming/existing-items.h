#ifndef STREAMING_EXISTING_ITEMS_H
#define STREAMING_EXISTING_ITEMS_H

#include <algorithm>
#include <cstddef>
#include <vector>

namespace Streaming
{
	struct ExistingItem
	{
		int priority;
		float distance;
		int id;
	};

	class ExistingItems
	{
	public:
		inline void clear()
		{
			items.clear();
			sorted = true;
		}

		inline void add(int priority, float distance, int id)
		{
			items.push_back(ExistingItem{ priority, distance, id });
			sorted = false;
		}

		inline bool empty() const
		{
			return items.empty();
		}

		inline std::size_t size() const
		{
			return items.size();
		}

		inline const std::vector<ExistingItem> &get() const
		{
			return items;
		}

		const ExistingItem *worst()
		{
			if (items.empty())
			{
				return nullptr;
			}
			if (!sorted)
			{
				std::sort(items.begin(), items.end(), isStreamedBefore);
				sorted = true;
			}
			return &items.back();
		}

		inline void removeWorst()
		{
			items.pop_back();
		}

		void remove(int id)
		{
			std::vector<ExistingItem>::iterator i = std::find_if(items.begin(), items.end(), [id](const ExistingItem &item) { return item.id == id; });
			if (i != items.end())
			{
				items.erase(i);
			}
		}

	private:
		static bool isStreamedBefore(const ExistingItem &a, const ExistingItem &b)
		{
			if (a.priority != b.priority)
			{
				return a.priority > b.priority;
			}
			return a.distance < b.distance;
		}

		std::vector<ExistingItem> items;
		bool sorted = true;
	};
}

#endif
