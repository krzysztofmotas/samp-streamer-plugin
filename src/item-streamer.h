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

#ifndef ITEM_STREAMER_H
#define ITEM_STREAMER_H

#include "cell.h"
#include "player.h"
#include "streaming/stream-mode.h"

#include <vector>

class ItemStreamer
{
public:
	ItemStreamer();

	inline bool getChunkStreamingEnabled()
	{
		return chunkStreamingEnabled;
	}

	inline void setChunkStreamingEnabled(bool enabled)
	{
		chunkStreamingEnabled = enabled;
	}

	void performPlayerChunkUpdate(Player &player, bool automatic);

	template<typename Traits>
	void updateItems(Player &player, const std::vector<SharedCell> &cells, bool immediate);

	std::size_t getChunkSize(int type);
	bool setChunkSize(int type, std::size_t value);

	inline std::size_t getMaterialChunkSize()
	{
		return materialChunkSize;
	}

	inline bool setMaterialChunkSize(std::size_t value)
	{
		if (value > 0)
		{
			materialChunkSize = value;
			return true;
		}
		return false;
	}

private:
	static bool isChunkStreamedType(int type);

	template<typename Traits>
	void discoverItems(Player &player, const std::vector<SharedCell> &cells);

	template<typename Traits>
	void streamItems(Player &player, Streaming::StreamMode mode);

	template<typename Traits>
	void streamPendingItems(Player &player, Streaming::StreamMode mode);

	template<typename Traits>
	void destroyItem(Player &player, std::unordered_map<int, int>::iterator internalItem);

	std::vector<int> streamedItemIds;
	std::size_t chunkSize[STREAMER_MAX_TYPES];
	std::size_t materialChunkSize;
	bool chunkStreamingEnabled;
};

#endif
