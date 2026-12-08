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

cell AMX_NATIVE_CALL Natives::CreateDynamicPickup(AMX *amx, cell *params)
{
	CHECK_PARAMS(11);
	if (!Utility::canCreateItem<STREAMER_TYPE_PICKUP>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedPickup pickup = Utility::newItem<STREAMER_TYPE_PICKUP>(amx);
	pickup->modelId = static_cast<int>(params[1]);
	pickup->type = static_cast<int>(params[2]);
	pickup->position = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
	Utility::setItemFilters(*pickup, params[6], params[7], params[8], params[10]);
	Utility::ensureAnyWorld(pickup->worlds);
	Utility::setItemStreamDistance(*pickup, amx_ctof(params[9]));
	pickup->priority = static_cast<int>(params[11]);
	return Utility::registerItem<STREAMER_TYPE_PICKUP>(pickup);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamicPickup(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::destroyItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamicPickup(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_PICKUP>(static_cast<int>(params[1]));
}
