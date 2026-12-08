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

#ifndef UTILITY_AMX_H
#define UTILITY_AMX_H

#include "misc.h"
#include "../item.h"

#define MAX_BUFFER (1024)

namespace Utility
{
	enum PublicCallback
	{
		PUBLIC_ON_DYNAMIC_OBJECT_MOVED,
		PUBLIC_ON_PLAYER_EDIT_DYNAMIC_OBJECT,
		PUBLIC_ON_PLAYER_SELECT_DYNAMIC_OBJECT,
		PUBLIC_ON_PLAYER_SHOOT_DYNAMIC_OBJECT,
		PUBLIC_ON_PLAYER_PICK_UP_DYNAMIC_PICKUP,
		PUBLIC_ON_PLAYER_ENTER_DYNAMIC_CP,
		PUBLIC_ON_PLAYER_LEAVE_DYNAMIC_CP,
		PUBLIC_ON_PLAYER_ENTER_DYNAMIC_RACE_CP,
		PUBLIC_ON_PLAYER_LEAVE_DYNAMIC_RACE_CP,
		PUBLIC_ON_PLAYER_ENTER_DYNAMIC_AREA,
		PUBLIC_ON_PLAYER_LEAVE_DYNAMIC_AREA,
		PUBLIC_ON_PLAYER_GIVE_DAMAGE_DYNAMIC_ACTOR,
		PUBLIC_ON_DYNAMIC_ACTOR_STREAM_IN,
		PUBLIC_ON_DYNAMIC_ACTOR_STREAM_OUT,
		PUBLIC_STREAMER_ON_ITEM_STREAM_IN,
		PUBLIC_STREAMER_ON_ITEM_STREAM_OUT,
		PUBLIC_STREAMER_ON_PLUGIN_ERROR,
		PUBLIC_CALLBACK_COUNT
	};

	cell AMX_NATIVE_CALL hookedNative(AMX *amx, cell *params);

	int checkInterfaceAndRegisterNatives(AMX *amx, AMX_NATIVE_INFO *amxNativeList);
	void destroyAllItemsInInterface(AMX *amx);
	void executeFinalAreaCallbacks(int areaid);
	void executeFinalAreaCallbacksForAllAreas(AMX *amx, bool ignoreInterface);
	void logError(const char *format, ...);

	bool findPublic(AMX *amx, PublicCallback callback, int &index);
	void forgetPublics(AMX *amx);

	template<typename T>
	bool convertArrayToContainer(AMX *amx, cell input, cell size, std::vector<T> &container)
	{
		cell *array = NULL;
		amx_GetAddr(amx, input, &array);
		container.clear();
		for (std::size_t i = 0; i < static_cast<std::size_t>(size); ++i)
		{
			if (!addToContainer(container, static_cast<T>(array[i])))
			{
				return false;
			}
		}
		return true;
	}

	template<typename T>
	bool convertArrayToContainer(AMX *amx, cell input, cell size, std::unordered_set<T> &container)
	{
		cell *array = NULL;
		amx_GetAddr(amx, input, &array);
		container.clear();
		for (std::size_t i = 0; i < static_cast<std::size_t>(size); ++i)
		{
			if (!addToContainer(container, static_cast<T>(array[i])))
			{
				return false;
			}
		}
		return true;
	}

	template<std::size_t N>
	bool convertArrayToContainer(AMX *amx, cell input, cell size, std::bitset<N> &container)
	{
		cell *array = NULL;
		amx_GetAddr(amx, input, &array);
		container.reset();
		for (std::size_t i = 0; i < static_cast<std::size_t>(size); ++i)
		{
			if (!addToContainer(container, static_cast<int>(array[i])))
			{
				return false;
			}
		}
		return true;
	}

	template<typename T>
	bool convertContainerToArray(AMX *amx, cell output, cell size, const std::vector<T> &container)
	{
		cell *array = NULL;
		std::size_t i = 0;
		amx_GetAddr(amx, output, &array);
		for (typename std::vector<T>::const_iterator c = container.begin(); c != container.end(); ++c)
		{
			if (i == static_cast<std::size_t>(size))
			{
				return false;
			}
			array[i++] = static_cast<cell>(*c);
		}
		return true;
	}

	template<typename T>
	bool convertContainerToArray(AMX *amx, cell output, cell size, const std::unordered_set<T> &container)
	{
		cell *array = NULL;
		std::size_t i = 0;
		amx_GetAddr(amx, output, &array);
		for (typename std::unordered_set<T>::const_iterator c = container.begin(); c != container.end(); ++c)
		{
			if (i == static_cast<std::size_t>(size))
			{
				return false;
			}
			array[i++] = static_cast<cell>(*c);
		}
		return true;
	}

	template<std::size_t N>
	bool convertContainerToArray(AMX *amx, cell output, cell size, const std::bitset<N> &container)
	{
		cell *array = NULL;
		std::size_t i = 0;
		amx_GetAddr(amx, output, &array);
		for (std::size_t c = 0; c < N; ++c)
		{
			if (i == static_cast<std::size_t>(size))
			{
				return false;
			}
			if (container[c])
			{
				array[i++] = static_cast<cell>(c);
			}
		}
		return true;
	}

	inline void convertArraysToItemFilters(AMX *amx, Item::Area &area, const cell *arrays, const cell *sizes)
	{
		convertArrayToContainer(amx, arrays[0], sizes[0], area.worlds);
		convertArrayToContainer(amx, arrays[1], sizes[1], area.interiors);
		convertArrayToContainer(amx, arrays[2], sizes[2], area.players);
	}

	template<typename T>
	inline void convertArraysToItemFilters(AMX *amx, T &item, const cell *arrays, const cell *sizes)
	{
		convertArrayToContainer(amx, arrays[0], sizes[0], item.worlds);
		convertArrayToContainer(amx, arrays[1], sizes[1], item.interiors);
		convertArrayToContainer(amx, arrays[2], sizes[2], item.players);
		convertArrayToContainer(amx, arrays[3], sizes[3], item.areas);
	}

	void convertArrayToPolygon(AMX *amx, cell input, cell size, Polygon2d &polygon);
	bool convertPolygonToArray(AMX *amx, cell output, cell size, Polygon2d &polygon);
	std::string convertNativeStringToString(AMX *amx, cell input);
	void convertStringToNativeString(AMX *amx, cell output, cell size, const std::string &string);
	void storeFloatInNative(AMX *amx, cell output, float number);
	void storeIntegerInNative(AMX *amx, cell output, int number);

	inline Eigen::Vector2f readVector2(const cell *params, int first)
	{
		return Eigen::Vector2f(amx_ctof(params[first]), amx_ctof(params[first + 1]));
	}

	inline Eigen::Vector3f readVector3(const cell *params, int first)
	{
		return Eigen::Vector3f(amx_ctof(params[first]), amx_ctof(params[first + 1]), amx_ctof(params[first + 2]));
	}

}

#endif
