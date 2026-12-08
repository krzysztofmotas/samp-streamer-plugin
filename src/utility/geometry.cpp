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

#include "geometry.h"
#include "../core.h"

using namespace Utility;

bool Utility::doesLineSegmentIntersectArea(const Eigen::Vector3f &lineSegmentStart, const Eigen::Vector3f &lineSegmentEnd, const Item::SharedArea &area)
{
	const Eigen::Vector2f &height = area->attach ? area->attach->height : area->height;
	const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position = area->attach ? area->attach->position : area->position;
	switch (area->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		{
			return doesLineSegmentIntersectCircleOrSphere(Eigen::Vector2f(lineSegmentStart[0], lineSegmentStart[1]), Eigen::Vector2f(lineSegmentEnd[0], lineSegmentEnd[1]), std::get<Eigen::Vector2f>(position), area->comparableSize);
		}
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			Box2d box2d = Box2d(Eigen::Vector2f(std::get<Eigen::Vector2f>(position)[0] - area->size, std::get<Eigen::Vector2f>(position)[1] - area->size), Eigen::Vector2f(std::get<Eigen::Vector2f>(position)[0] + area->size, std::get<Eigen::Vector2f>(position)[1] + area->size));
			Box3d box3d = Box3d(Eigen::Vector3f(box2d.min_corner()[0], box2d.min_corner()[1], height[0]), Eigen::Vector3f(box2d.max_corner()[0], box2d.max_corner()[1], height[1]));
			return doesLineSegmentIntersectBox(lineSegmentStart, lineSegmentEnd, box3d);
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			return doesLineSegmentIntersectCircleOrSphere(lineSegmentStart, lineSegmentEnd, std::get<Eigen::Vector3f>(position), area->comparableSize);
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			return doesLineSegmentIntersectBox(Eigen::Vector2f(lineSegmentStart[0], lineSegmentStart[1]), Eigen::Vector2f(lineSegmentEnd[0], lineSegmentEnd[1]), std::get<Box2d>(position));
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			return doesLineSegmentIntersectBox(lineSegmentStart, lineSegmentEnd, std::get<Box3d>(position));
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			Box2d box2d = boost::geometry::return_envelope<Box2d>(std::get<Polygon2d>(position));
			Box3d box3d = Box3d(Eigen::Vector3f(box2d.min_corner()[0], box2d.min_corner()[1], height[0]), Eigen::Vector3f(box2d.max_corner()[0], box2d.max_corner()[1], height[1]));
			return doesLineSegmentIntersectBox(lineSegmentStart, lineSegmentEnd, box3d);
		}
	}
	return false;
}

bool Utility::isPointInArea(const Eigen::Vector3f &point, const Item::SharedArea &area)
{
	const Eigen::Vector2f &height = area->attach ? area->attach->height : area->height;
	const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position = area->attach ? area->attach->position : area->position;
	switch (area->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		{
			return boost::geometry::comparable_distance(Eigen::Vector2f(point[0], point[1]), std::get<Eigen::Vector2f>(position)) < area->comparableSize;
		}
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			if ((almostEquals(point[2], height[0]) || (point[2] > height[0])) && (almostEquals(point[2], height[1]) || (point[2] < height[1])))
			{
				return boost::geometry::comparable_distance(Eigen::Vector2f(point[0], point[1]), std::get<Eigen::Vector2f>(position)) < area->comparableSize;
			}
			return false;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			return boost::geometry::comparable_distance(point, std::get<Eigen::Vector3f>(position)) < area->comparableSize;
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			return boost::geometry::covered_by(Eigen::Vector2f(point[0], point[1]), std::get<Box2d>(position));
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			return boost::geometry::covered_by(point, std::get<Box3d>(position));
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			if ((almostEquals(point[2], height[0]) || (point[2] > height[0])) && (almostEquals(point[2], height[1]) || (point[2] < height[1])))
			{
				return boost::geometry::covered_by(Eigen::Vector2f(point[0], point[1]), std::get<Polygon2d>(position));
			}
			return false;
		}
	}
	return false;
}

float Utility::getVerticalDistanceToRange(float z, const Eigen::Vector2f &height)
{
	if (!std::isinf(height[0]) && z < height[0])
	{
		return height[0] - z;
	}
	if (!std::isinf(height[1]) && z > height[1])
	{
		return z - height[1];
	}
	return 0.0f;
}

void Utility::updateAreaBounds(const Item::SharedArea &area)
{
	const float margin = 0.01f;
	const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position = area->attach ? area->attach->position : area->position;
	Eigen::Vector2f minimum = Eigen::Vector2f::Constant(std::numeric_limits<float>::infinity());
	Eigen::Vector2f maximum = Eigen::Vector2f::Constant(-std::numeric_limits<float>::infinity());
	switch (area->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			const float radius = std::sqrt(area->comparableSize);
			minimum = std::get<Eigen::Vector2f>(position) - Eigen::Vector2f::Constant(radius);
			maximum = std::get<Eigen::Vector2f>(position) + Eigen::Vector2f::Constant(radius);
			break;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			const float radius = std::sqrt(area->comparableSize);
			const Eigen::Vector3f &center = std::get<Eigen::Vector3f>(position);
			minimum = Eigen::Vector2f(center[0] - radius, center[1] - radius);
			maximum = Eigen::Vector2f(center[0] + radius, center[1] + radius);
			break;
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			const Box2d &box = std::get<Box2d>(position);
			minimum = box.min_corner().cwiseMin(box.max_corner());
			maximum = box.min_corner().cwiseMax(box.max_corner());
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			const Box3d &box = std::get<Box3d>(position);
			minimum = Eigen::Vector2f(std::min(box.min_corner()[0], box.max_corner()[0]), std::min(box.min_corner()[1], box.max_corner()[1]));
			maximum = Eigen::Vector2f(std::max(box.min_corner()[0], box.max_corner()[0]), std::max(box.min_corner()[1], box.max_corner()[1]));
			break;
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			const Polygon2d &polygon = std::get<Polygon2d>(position);
			for (std::vector<Eigen::Vector2f>::const_iterator p = polygon.outer().begin(); p != polygon.outer().end(); ++p)
			{
				minimum = minimum.cwiseMin(*p);
				maximum = maximum.cwiseMax(*p);
			}
			break;
		}
	}
	if (!(minimum.allFinite() && maximum.allFinite()))
	{
		area->boundsMin.fill(std::numeric_limits<float>::infinity());
		area->boundsMax.fill(-std::numeric_limits<float>::infinity());
		return;
	}
	area->boundsMin = minimum - Eigen::Vector2f::Constant(margin);
	area->boundsMax = maximum + Eigen::Vector2f::Constant(margin);
}

void Utility::constructAttachedArea(const Item::SharedArea &area, const std::variant<float, Eigen::Vector3f, Eigen::Vector4f> &orientation, const Eigen::Vector3f location)
{
	if (area->attach)
	{
		Eigen::Vector3f position = location;
		if (!area->attach->positionOffset.isZero())
		{
			Utility::projectPoint(area->attach->positionOffset, orientation, position);
		}
		switch (area->type)
		{
			case STREAMER_AREA_TYPE_CIRCLE:
			{
				area->attach->position = Eigen::Vector2f(position[0], position[1]);
				break;
			}
			case STREAMER_AREA_TYPE_CYLINDER:
			{
				area->attach->height = Eigen::Vector2f(position[2] + area->height[0], position[2] + area->height[1]);
				area->attach->position = Eigen::Vector2f(position[0], position[1]);
				break;
			}
			case STREAMER_AREA_TYPE_SPHERE:
			{
				area->attach->position = position;
				break;
			}
			case STREAMER_AREA_TYPE_RECTANGLE:
			{
				std::get<Box2d>(area->attach->position).min_corner() = Eigen::Vector2f(position[0], position[1]) + std::get<Box2d>(area->position).min_corner();
				std::get<Box2d>(area->attach->position).max_corner() = Eigen::Vector2f(position[0], position[1]) + std::get<Box2d>(area->position).max_corner();
				boost::geometry::correct(std::get<Box2d>(area->attach->position));
				break;
			}
			case STREAMER_AREA_TYPE_CUBOID:
			{
				std::get<Box3d>(area->attach->position).min_corner() = position + std::get<Box3d>(area->position).min_corner();
				std::get<Box3d>(area->attach->position).max_corner() = position + std::get<Box3d>(area->position).max_corner();
				boost::geometry::correct(std::get<Box3d>(area->attach->position));
				break;
			}
			case STREAMER_AREA_TYPE_POLYGON:
			{
				area->attach->height = Eigen::Vector2f(position[2] + area->height[0], position[2] + area->height[1]);
				std::vector<Eigen::Vector2f> points;
				for (std::vector<Eigen::Vector2f>::iterator p = std::get<Polygon2d>(area->position).outer().begin(); p != std::get<Polygon2d>(area->position).outer().end(); ++p)
				{
					points.push_back(Eigen::Vector2f(position[0], position[1]) + Eigen::Vector2f(p->data()[0], p->data()[1]));
				}
				boost::geometry::assign_points(std::get<Polygon2d>(area->attach->position), points);
				boost::geometry::correct(std::get<Polygon2d>(area->attach->position));
				break;
			}
		}
	}
}

void Utility::projectPoint(const Eigen::Vector3f &point, const std::variant<float, Eigen::Vector3f, Eigen::Vector4f> &orientation, Eigen::Vector3f &position)
{
	switch (orientation.index())
	{
		case 0:
		{
			projectPoint(point, std::get<float>(orientation), position);
			break;
		}
		case 1:
		{
			projectPoint(point, std::get<Eigen::Vector3f>(orientation), position);
			break;
		}
		case 2:
		{
			projectPoint(point, std::get<Eigen::Vector4f>(orientation), position);
			break;
		}
	}
}

void Utility::projectPoint(const Eigen::Vector3f &point, const float &heading, Eigen::Vector3f &position)
{
	float angle = (std::atan2(point[0], point[1]) * (180.0f / (std::atan(1.0f) * 4.0f))) - heading, distance = std::sqrt((point[0] * point[0]) + (point[1] * point[1]));
	position[0] += distance * std::sin(angle * ((std::atan(1.0f) * 4.0f) / 180.0f));
	position[1] += distance * std::cos(angle * ((std::atan(1.0f) * 4.0f) / 180.0f));
	position[2] += point[2];
}

void Utility::projectPoint(const Eigen::Vector3f &point, const Eigen::Vector3f &rotation, Eigen::Vector3f &position)
{
	Eigen::Vector3f rotRad = rotation * ((std::atan(1.0f) * 4.0f) / 180.0f), rotCos(std::cos(rotRad[0]), std::cos(rotRad[1]), std::cos(rotRad[2])), rotSin(std::sin(rotRad[0]), std::sin(rotRad[1]), std::sin(rotRad[2]));
	position[0] += (point[0] * rotCos[1] * rotCos[2]) - (point[0] * rotSin[0] * rotSin[1] * rotSin[2]) - (point[1] * rotCos[0] * rotSin[2]) + (point[2] * rotSin[1] * rotCos[2]) + (point[2] * rotSin[0] * rotCos[1] * rotSin[2]);
	position[1] += (point[0] * rotCos[1] * rotSin[2]) + (point[0] * rotSin[0] * rotSin[1] * rotCos[2]) + (point[1] * rotCos[0] * rotCos[2]) + (point[2] * rotSin[1] * rotSin[2]) - (point[2] * rotSin[0] * rotCos[1] * rotCos[2]);
	position[2] += -(point[0] * rotCos[0] * rotSin[1]) + (point[1] * rotSin[0]) + (point[2] * rotCos[0] * rotCos[1]);
}

void Utility::projectPoint(const Eigen::Vector3f &point, const Eigen::Vector4f &quaternion, Eigen::Vector3f &position)
{
	Eigen::Matrix3f matrix = Eigen::Matrix3f::Zero();
	matrix(0, 0) = 1 - 2 * ((quaternion[1] * quaternion[1]) + (quaternion[2] * quaternion[2]));
	matrix(0, 1) = 2 * ((quaternion[0] * quaternion[1]) - (quaternion[2] * quaternion[3]));
	matrix(0, 2) = 2 * ((quaternion[0] * quaternion[2]) + (quaternion[1] * quaternion[3]));
	matrix(1, 0) = 2 * ((quaternion[0] * quaternion[1]) + (quaternion[2] * quaternion[3]));
	matrix(1, 1) = 1 - 2 * ((quaternion[0] * quaternion[0]) + (quaternion[2] * quaternion[2]));
	matrix(1, 2) = 2 * ((quaternion[1] * quaternion[2]) - (quaternion[0] * quaternion[3]));
	matrix(2, 0) = 2 * ((quaternion[0] * quaternion[2]) - (quaternion[1] * quaternion[3]));
	matrix(2, 1) = 2 * ((quaternion[1] * quaternion[2]) + (quaternion[0] * quaternion[3]));
	matrix(2, 2) = 1 - 2 * ((quaternion[0] * quaternion[0]) + (quaternion[1] * quaternion[1]));
	position[0] += (point[2] * matrix(2, 0)) + (point[1] * matrix(2, 1)) + (point[0] * matrix(2, 2));
	position[1] += -((point[2] * matrix(1, 0)) + (point[1] * matrix(1, 1)) + (point[0] * matrix(1, 2)));
	position[2] += (point[2] * matrix(0, 0)) + (point[1] * matrix(0, 1)) + (point[0] * matrix(0, 2));
}
