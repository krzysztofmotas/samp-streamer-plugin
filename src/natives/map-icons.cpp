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

#include "../main.h"

#include "../natives.h"
#include "../core.h"
#include "../utility.h"
#include "../utility/item-lookup.h"

cell AMX_NATIVE_CALL Natives::CreateDynamicMapIcon(AMX *amx, cell *params)
{
	CHECK_PARAMS(12);
	if (!Utility::canCreateItem<STREAMER_TYPE_MAP_ICON>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedMapIcon mapIcon = Utility::newItem<STREAMER_TYPE_MAP_ICON>(amx);
	mapIcon->position = Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]));
	mapIcon->type = static_cast<int>(params[4]);
	mapIcon->color = static_cast<int>(params[5]);
	Utility::setItemFilters(*mapIcon, params[6], params[7], params[8], params[11]);
	Utility::setItemStreamDistance(*mapIcon, amx_ctof(params[9]));
	mapIcon->style = static_cast<int>(params[10]);
	mapIcon->priority = static_cast<int>(params[12]);
	return Utility::registerItem<STREAMER_TYPE_MAP_ICON>(mapIcon);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamicMapIcon(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::destroyItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamicMapIcon(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_MAP_ICON>(static_cast<int>(params[1]));
}
