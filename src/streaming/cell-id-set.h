#ifndef STREAMING_CELL_ID_SET_H
#define STREAMING_CELL_ID_SET_H

#include "../common.h"

#include <array>
#include <cstddef>

namespace Streaming
{
	class CellIdSet
	{
	public:
		static const std::size_t MAX_CELLS = 9;

		inline void insert(const CellId &cellId)
		{
			if (count < cellIds.size() && !contains(cellId))
			{
				cellIds[count++] = cellId;
			}
		}

		inline bool contains(const CellId &cellId) const
		{
			for (std::size_t i = 0; i < count; ++i)
			{
				if (cellIds[i] == cellId)
				{
					return true;
				}
			}
			return false;
		}

	private:
		std::array<CellId, MAX_CELLS> cellIds;
		std::size_t count = 0;
	};
}

#endif
