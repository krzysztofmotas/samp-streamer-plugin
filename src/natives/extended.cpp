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


cell AMX_NATIVE_CALL Natives::CreateDynamicObjectEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(18);
	if (!Utility::canCreateItem<STREAMER_TYPE_OBJECT>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedObject object = Utility::newItem<STREAMER_TYPE_OBJECT>(amx);
	object->modelId = static_cast<int>(params[1]);
	object->position = Eigen::Vector3f(amx_ctof(params[2]), amx_ctof(params[3]), amx_ctof(params[4]));
	object->rotation = Eigen::Vector3f(amx_ctof(params[5]), amx_ctof(params[6]), amx_ctof(params[7]));
	Utility::setItemStreamDistance(*object, amx_ctof(params[8]));
	object->drawDistance = amx_ctof(params[9]);
	Utility::convertArraysToItemFilters(amx, *object, params + 10, params + 15);
	object->priority = static_cast<int>(params[14]);
	return Utility::registerItem<STREAMER_TYPE_OBJECT>(object);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicPickupEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(15);
	if (!Utility::canCreateItem<STREAMER_TYPE_PICKUP>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedPickup pickup = Utility::newItem<STREAMER_TYPE_PICKUP>(amx);
	pickup->modelId = static_cast<int>(params[1]);
	pickup->type = static_cast<int>(params[2]);
	pickup->position = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
	Utility::setItemStreamDistance(*pickup, amx_ctof(params[6]));
	Utility::convertArraysToItemFilters(amx, *pickup, params + 7, params + 12);
	Utility::ensureAnyWorld(pickup->worlds);
	pickup->priority = static_cast<int>(params[11]);
	return Utility::registerItem<STREAMER_TYPE_PICKUP>(pickup);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCPEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(14);
	if (!Utility::canCreateItem<STREAMER_TYPE_CP>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedCheckpoint checkpoint = Utility::newItem<STREAMER_TYPE_CP>(amx);
	checkpoint->position = Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]));
	checkpoint->size = amx_ctof(params[4]);
	Utility::setItemStreamDistance(*checkpoint, amx_ctof(params[5]));
	Utility::convertArraysToItemFilters(amx, *checkpoint, params + 6, params + 11);
	checkpoint->priority = static_cast<int>(params[10]);
	return Utility::registerItem<STREAMER_TYPE_CP>(checkpoint);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicRaceCPEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(18);
	if (!Utility::canCreateItem<STREAMER_TYPE_RACE_CP>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedRaceCheckpoint raceCheckpoint = Utility::newItem<STREAMER_TYPE_RACE_CP>(amx);
	raceCheckpoint->type = static_cast<int>(params[1]);
	raceCheckpoint->position = Eigen::Vector3f(amx_ctof(params[2]), amx_ctof(params[3]), amx_ctof(params[4]));
	raceCheckpoint->next = Eigen::Vector3f(amx_ctof(params[5]), amx_ctof(params[6]), amx_ctof(params[7]));
	raceCheckpoint->size = amx_ctof(params[8]);
	Utility::setItemStreamDistance(*raceCheckpoint, amx_ctof(params[9]));
	Utility::convertArraysToItemFilters(amx, *raceCheckpoint, params + 10, params + 15);
	raceCheckpoint->priority = static_cast<int>(params[14]);
	return Utility::registerItem<STREAMER_TYPE_RACE_CP>(raceCheckpoint);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicMapIconEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(16);
	if (!Utility::canCreateItem<STREAMER_TYPE_MAP_ICON>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedMapIcon mapIcon = Utility::newItem<STREAMER_TYPE_MAP_ICON>(amx);
	mapIcon->position = Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]));
	mapIcon->type = static_cast<int>(params[4]);
	mapIcon->color = static_cast<int>(params[5]);
	mapIcon->style = static_cast<int>(params[6]);
	Utility::setItemStreamDistance(*mapIcon, amx_ctof(params[7]));
	Utility::convertArraysToItemFilters(amx, *mapIcon, params + 8, params + 13);
	mapIcon->priority = static_cast<int>(params[12]);
	return Utility::registerItem<STREAMER_TYPE_MAP_ICON>(mapIcon);
}

cell AMX_NATIVE_CALL Natives::CreateDynamic3DTextLabelEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(19);
	if (!Utility::canCreateItem<STREAMER_TYPE_3D_TEXT_LABEL>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedTextLabel textLabel = Utility::newItem<STREAMER_TYPE_3D_TEXT_LABEL>(amx);
	textLabel->text = Utility::convertNativeStringToString(amx, params[1]);
	textLabel->color = static_cast<int>(params[2]);
	textLabel->position = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
	textLabel->drawDistance = amx_ctof(params[6]);
	Utility::setTextLabelAttachment(textLabel, static_cast<int>(params[7]), static_cast<int>(params[8]));
	textLabel->testLOS = static_cast<int>(params[9]) != 0;
	Utility::setItemStreamDistance(*textLabel, amx_ctof(params[10]));
	Utility::convertArraysToItemFilters(amx, *textLabel, params + 11, params + 16);
	textLabel->priority = static_cast<int>(params[15]);
	return Utility::registerItem<STREAMER_TYPE_3D_TEXT_LABEL>(textLabel);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCircleEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(10);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CIRCLE;
	area->position = Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2]));
	Utility::setAreaRadius(*area, amx_ctof(params[3]));
	Utility::convertArraysToItemFilters(amx, *area, params + 4, params + 8);
	area->priority = static_cast<int>(params[7]);
  	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCylinderEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(12);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CYLINDER;
	area->position = Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2]));
	area->height = Eigen::Vector2f(amx_ctof(params[3]), amx_ctof(params[4]));
	Utility::setAreaRadius(*area, amx_ctof(params[5]));
	Utility::convertArraysToItemFilters(amx, *area, params + 6, params + 10);
	area->priority = static_cast<int>(params[9]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicSphereEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(11);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_SPHERE;
	area->position = Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3]));
	Utility::setAreaRadius(*area, amx_ctof(params[4]));
	Utility::convertArraysToItemFilters(amx, *area, params + 5, params + 9);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicRectangleEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(11);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_RECTANGLE;
	area->position = Box2d(Eigen::Vector2f(amx_ctof(params[1]), amx_ctof(params[2])), Eigen::Vector2f(amx_ctof(params[3]), amx_ctof(params[4])));
	Utility::updateAreaSize(*area);
	Utility::convertArraysToItemFilters(amx, *area, params + 5, params + 9);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCuboidEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(13);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CUBOID;
	area->position = Box3d(Eigen::Vector3f(amx_ctof(params[1]), amx_ctof(params[2]), amx_ctof(params[3])), Eigen::Vector3f(amx_ctof(params[4]), amx_ctof(params[5]), amx_ctof(params[6])));
	Utility::updateAreaSize(*area);
	Utility::convertArraysToItemFilters(amx, *area, params + 7, params + 11);
	area->priority = static_cast<int>(params[10]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicPolygonEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(11);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	if (static_cast<int>(params[4]) < 6 || static_cast<int>(params[4]) % 2)
	{
		Utility::logError("CreateDynamicPolygonEx: Number of points must be divisible by 2 and bigger or equal to 6.");
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_POLYGON;
	Utility::convertArrayToPolygon(amx, params[1], params[4], std::get<Polygon2d>(area->position));
	area->height = Eigen::Vector2f(amx_ctof(params[2]), amx_ctof(params[3]));
	Utility::updateAreaSize(*area);
	Utility::convertArraysToItemFilters(amx, *area, params + 5, params + 9);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicActorEx(AMX *amx, cell *params)
{
	CHECK_PARAMS(17);
	if (!Utility::canCreateItem<STREAMER_TYPE_ACTOR>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedActor actor = Utility::newItem<STREAMER_TYPE_ACTOR>(amx);
	actor->modelId = static_cast<int>(params[1]);
	actor->position = Eigen::Vector3f(amx_ctof(params[2]), amx_ctof(params[3]), amx_ctof(params[4]));
	actor->rotation = amx_ctof(params[5]);
	actor->invulnerable = static_cast<int>(params[6]) != 0;
	actor->health = amx_ctof(params[7]);
	Utility::setItemStreamDistance(*actor, amx_ctof(params[8]));
	Utility::convertArraysToItemFilters(amx, *actor, params + 9, params + 14);
	Utility::ensureAnyWorld(actor->worlds);
	actor->priority = static_cast<int>(params[13]);
	return Utility::registerItem<STREAMER_TYPE_ACTOR>(actor);
}
