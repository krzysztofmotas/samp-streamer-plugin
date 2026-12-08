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

static float getAreaComparableDistance(const Item::Area &area, const Eigen::Vector3f &point)
{
	const Eigen::Vector2f planarPoint(point[0], point[1]);
	switch (area.type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			return static_cast<float>(boost::geometry::comparable_distance(planarPoint, std::get<Eigen::Vector2f>(area.position)));
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			return static_cast<float>(boost::geometry::comparable_distance(point, std::get<Eigen::Vector3f>(area.position)));
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			return static_cast<float>(boost::geometry::comparable_distance(planarPoint, boost::geometry::return_centroid<Eigen::Vector2f>(std::get<Box2d>(area.position))));
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			return static_cast<float>(boost::geometry::comparable_distance(point, boost::geometry::return_centroid<Eigen::Vector3f>(std::get<Box3d>(area.position))));
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			return static_cast<float>(boost::geometry::comparable_distance(planarPoint, boost::geometry::return_centroid<Eigen::Vector2f>(std::get<Polygon2d>(area.position))));
		}
	}
	return 0.0f;
}

static cell storeOrderedAreas(AMX *amx, const std::multimap<float, int> &orderedAreas, cell output, cell size)
{
	std::vector<int> finalAreas;
	finalAreas.reserve(orderedAreas.size());
	for (std::multimap<float, int>::const_iterator i = orderedAreas.begin(); i != orderedAreas.end(); ++i)
	{
		finalAreas.push_back(i->second);
	}
	Utility::convertContainerToArray(amx, output, size, finalAreas);
	return static_cast<cell>(finalAreas.size());
}

template<typename F>
static void forEachAreaAtPoint(const Eigen::Vector3f &point, F callback)
{
	std::vector<SharedCell> pointCells;
	core->getGrid()->findMinimalCellsForPoint(Eigen::Vector2f(point[0], point[1]), pointCells);
	for (std::vector<SharedCell>::const_iterator c = pointCells.begin(); c != pointCells.end(); ++c)
	{
		for (std::vector<Item::SharedArea>::const_iterator a = (*c)->areas.get().begin(); a != (*c)->areas.get().end(); ++a)
		{
			if (Utility::isPointInArea(point, *a))
			{
				callback(*a);
			}
		}
	}
}

static bool isAttachableObject(int objectId, int objectType)
{
	return objectType == STREAMER_OBJECT_TYPE_DYNAMIC ? objectId != INVALID_STREAMER_ID : objectId != INVALID_OBJECT_ID;
}

static void attachArea(const Item::SharedArea &area, const Eigen::Vector3f &positionOffset)
{
	area->attach = std::make_shared<Item::Area::Attach>();
	area->attach->object = std::make_tuple(INVALID_STREAMER_ID, STREAMER_OBJECT_TYPE_DYNAMIC, INVALID_PLAYER_ID);
	area->attach->player = INVALID_PLAYER_ID;
	area->attach->vehicle = INVALID_VEHICLE_ID;
	area->attach->position = area->position;
	area->attach->positionOffset = positionOffset;
	core->getStreamer()->attachedAreas.insert(area);
}

static void detachArea(const Item::SharedArea &area)
{
	area->attach.reset();
	core->getStreamer()->attachedAreas.erase(area);
	core->getGrid()->removeArea(area, true);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCircle(AMX *amx, cell *params)
{
	CHECK_PARAMS(7);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CIRCLE;
	area->position = Utility::readVector2(params, 1);
	Utility::setAreaRadius(*area, amx_ctof(params[3]));
	Utility::setItemFilters(*area, params[4], params[5], params[6]);
	area->priority = static_cast<int>(params[7]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCylinder(AMX *amx, cell *params)
{
	CHECK_PARAMS(9);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CYLINDER;
	area->position = Utility::readVector2(params, 1);
	area->height = Utility::readVector2(params, 3);
	Utility::setAreaRadius(*area, amx_ctof(params[5]));
	Utility::setItemFilters(*area, params[6], params[7], params[8]);
	area->priority = static_cast<int>(params[9]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicSphere(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_SPHERE;
	area->position = Utility::readVector3(params, 1);
	Utility::setAreaRadius(*area, amx_ctof(params[4]));
	Utility::setItemFilters(*area, params[5], params[6], params[7]);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicRectangle(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_RECTANGLE;
	area->position = Box2d(Utility::readVector2(params, 1), Utility::readVector2(params, 3));
	Utility::updateAreaSize(*area);
	Utility::setItemFilters(*area, params[5], params[6], params[7]);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicCuboid(AMX *amx, cell *params)
{
	CHECK_PARAMS(10);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_CUBOID;
	area->position = Box3d(Utility::readVector3(params, 1), Utility::readVector3(params, 4));
	Utility::updateAreaSize(*area);
	Utility::setItemFilters(*area, params[7], params[8], params[9]);
	area->priority = static_cast<int>(params[10]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::CreateDynamicPolygon(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	if (!Utility::canCreateItem<STREAMER_TYPE_AREA>())
	{
		return INVALID_STREAMER_ID;
	}
	if (static_cast<int>(params[4]) < 6 || static_cast<int>(params[4]) % 2)
	{
		Utility::logError("CreateDynamicPolygon: Number of points must be divisible by 2 and bigger or equal to 6.");
		return INVALID_STREAMER_ID;
	}
	Item::SharedArea area = Utility::newItem<STREAMER_TYPE_AREA>(amx);
	area->type = STREAMER_AREA_TYPE_POLYGON;
	Utility::convertArrayToPolygon(amx, params[1], params[4], std::get<Polygon2d>(area->position));
	area->height = Utility::readVector2(params, 2);
	Utility::updateAreaSize(*area);
	Utility::setItemFilters(*area, params[5], params[6], params[7]);
	area->priority = static_cast<int>(params[8]);
	return Utility::registerItem<STREAMER_TYPE_AREA>(area);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Utility::executeFinalAreaCallbacks(static_cast<int>(params[1]));
	return Utility::destroyItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::GetDynamicAreaType(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return -1;
	}
	return a->type;
}

cell AMX_NATIVE_CALL Natives::GetDynamicPolygonPoints(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a || a->type != STREAMER_AREA_TYPE_POLYGON)
	{
		return 0;
	}
	Utility::convertPolygonToArray(amx, params[2], params[3], std::get<Polygon2d>(a->position));
	return static_cast<cell>(std::get<Polygon2d>(a->position).outer().size());
}

cell AMX_NATIVE_CALL Natives::GetDynamicPolygonNumberPoints(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a || a->type != STREAMER_AREA_TYPE_POLYGON)
	{
		return 0;
	}
	return static_cast<cell>(std::get<Polygon2d>(a->position).outer().size());
}

cell AMX_NATIVE_CALL Natives::IsPlayerInDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	int areaId = static_cast<int>(params[2]);
	if (!static_cast<int>(params[3]))
	{
		return static_cast<cell>(p->internalAreas.find(areaId) != p->internalAreas.end());
	}
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(areaId);
	if (!a)
	{
		return 0;
	}
	return static_cast<cell>(core->getStreamer()->processPlayerArea(*p, a, ompgdk::GetPlayerState(p->playerId)) != 0);
}

cell AMX_NATIVE_CALL Natives::IsPlayerInAnyDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	if (!static_cast<int>(params[2]))
	{
		return static_cast<cell>(!p->internalAreas.empty());
	}
	int state = ompgdk::GetPlayerState(p->playerId);
	for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		if (core->getStreamer()->processPlayerArea(*p, a->second, state) != 0)
		{
			return 1;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::IsAnyPlayerInDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	int areaId = static_cast<int>(params[1]);
	if (!static_cast<int>(params[2]))
	{
		for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
		{
			if (p->second.internalAreas.find(areaId) != p->second.internalAreas.end())
			{
				return 1;
			}
		}
		return 0;
	}
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(areaId);
	if (!a)
	{
		return 0;
	}
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		if (core->getStreamer()->processPlayerArea(p->second, a, ompgdk::GetPlayerState(p->second.playerId)))
		{
			return 1;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::IsAnyPlayerInAnyDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	bool recheck = static_cast<int>(params[1]) != 0;
	for (std::unordered_map<int, Player>::iterator p = core->getData()->players.begin(); p != core->getData()->players.end(); ++p)
	{
		if (!recheck)
		{
			if (!p->second.internalAreas.empty())
			{
				return 1;
			}
			continue;
		}
		int state = ompgdk::GetPlayerState(p->second.playerId);
		for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
		{
			if (core->getStreamer()->processPlayerArea(p->second, a->second, state) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::IsPointInDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	return Utility::isPointInArea(Utility::readVector3(params, 2), a);
}

cell AMX_NATIVE_CALL Natives::IsPointInAnyDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	const Eigen::Vector3f point = Utility::readVector3(params, 1);
	for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		if (Utility::isPointInArea(point, a->second))
		{
			return 1;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::IsLineInDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(7);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	return Utility::doesLineSegmentIntersectArea(Utility::readVector3(params, 2), Utility::readVector3(params, 5), a);
}

cell AMX_NATIVE_CALL Natives::IsLineInAnyDynamicArea(AMX *amx, cell *params)
{
	CHECK_PARAMS(6);
	const Eigen::Vector3f lineStart = Utility::readVector3(params, 1), lineEnd = Utility::readVector3(params, 4);
	for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		if (Utility::doesLineSegmentIntersectArea(lineStart, lineEnd, a->second))
		{
			return 1;
		}
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::GetPlayerDynamicAreas(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	std::multimap<float, int> orderedAreas;
	for (std::unordered_set<int>::iterator i = p->internalAreas.begin(); i != p->internalAreas.end(); ++i)
	{
		const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(*i);
		if (a)
		{
			orderedAreas.insert(std::make_pair(getAreaComparableDistance(*a, p->position), a->areaId));
		}
	}
	return storeOrderedAreas(amx, orderedAreas, params[2], params[3]);
}

cell AMX_NATIVE_CALL Natives::GetPlayerNumberDynamicAreas(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	return static_cast<cell>(p->internalAreas.size());
}

cell AMX_NATIVE_CALL Natives::GetDynamicAreasForPoint(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	const Eigen::Vector3f point = Utility::readVector3(params, 1);
	std::multimap<float, int> orderedAreas;
	forEachAreaAtPoint(point, [&](const Item::SharedArea &area)
	{
		orderedAreas.insert(std::make_pair(getAreaComparableDistance(*area, point), area->areaId));
	});
	return storeOrderedAreas(amx, orderedAreas, params[4], params[5]);
}

cell AMX_NATIVE_CALL Natives::GetNumberDynamicAreasForPoint(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	int areaCount = 0;
	forEachAreaAtPoint(Utility::readVector3(params, 1), [&](const Item::SharedArea &area)
	{
		++areaCount;
	});
	return static_cast<cell>(areaCount);
}

cell AMX_NATIVE_CALL Natives::GetDynamicAreasForLine(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	const Eigen::Vector3f lineStart = Utility::readVector3(params, 1), lineEnd = Utility::readVector3(params, 4);
	std::multimap<float, int> orderedAreas;
	for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		if (Utility::doesLineSegmentIntersectArea(lineStart, lineEnd, a->second))
		{
			orderedAreas.insert(std::make_pair(getAreaComparableDistance(*a->second, lineStart), a->first));
		}
	}
	return storeOrderedAreas(amx, orderedAreas, params[7], params[8]);
}

cell AMX_NATIVE_CALL Natives::GetNumberDynamicAreasForLine(AMX *amx, cell *params)
{
	CHECK_PARAMS(6);
	const Eigen::Vector3f lineStart = Utility::readVector3(params, 1), lineEnd = Utility::readVector3(params, 4);
	int areaCount = 0;
	for (std::unordered_map<int, Item::SharedArea>::const_iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		if (Utility::doesLineSegmentIntersectArea(lineStart, lineEnd, a->second))
		{
			++areaCount;
		}
	}
	return static_cast<cell>(areaCount);
}

cell AMX_NATIVE_CALL Natives::AttachDynamicAreaToObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(7);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	int objectId = static_cast<int>(params[2]), objectType = static_cast<int>(params[3]);
	if (isAttachableObject(objectId, objectType))
	{
		attachArea(a, Utility::readVector3(params, 5));
		a->attach->object = std::make_tuple(objectId, objectType, static_cast<int>(params[4]));
	}
	else if (a->attach && isAttachableObject(std::get<0>(a->attach->object), std::get<1>(a->attach->object)))
	{
		detachArea(a);
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::AttachDynamicAreaToPlayer(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	int playerId = static_cast<int>(params[2]);
	if (playerId != INVALID_PLAYER_ID)
	{
		attachArea(a, Utility::readVector3(params, 3));
		a->attach->player = playerId;
	}
	else if (a->attach && a->attach->player != INVALID_PLAYER_ID)
	{
		detachArea(a);
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::AttachDynamicAreaToVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	int vehicleId = static_cast<int>(params[2]);
	if (vehicleId != INVALID_VEHICLE_ID)
	{
		attachArea(a, Utility::readVector3(params, 3));
		a->attach->vehicle = vehicleId;
	}
	else if (a->attach && a->attach->vehicle != INVALID_VEHICLE_ID)
	{
		detachArea(a);
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::ToggleDynAreaSpectateMode(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	a->spectateMode = static_cast<int>(params[2]) != 0;
	return 1;
}

cell AMX_NATIVE_CALL Natives::IsToggleDynAreaSpectateMode(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedArea &a = Utility::findItem<STREAMER_TYPE_AREA>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	return static_cast<cell>(a->spectateMode != 0);
}
