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

#include "main.h"

#include "grid.h"
#include "core.h"
#include "streaming/item-traits.h"

Grid::Grid()
{
	cellDistance = 360000.0f;
	cellSize = 300.0f;
	globalCell = std::make_shared<Cell>();
	calculateTranslationMatrix();
}

template<typename Traits>
static Streaming::CellItemSummary getItemSummary(const typename Traits::ItemType &item)
{
	if constexpr (Traits::summarized)
	{
		return Streaming::summarizeItem<Traits>(item);
	}
	else
	{
		return Streaming::CellItemSummary();
	}
}

template<typename Traits>
void Grid::addItem(const typename Traits::SharedItem &item)
{
	if (item->comparableStreamDistance > cellDistance || item->comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
	{
		Traits::cellItems(*globalCell).add(item, getItemSummary<Traits>(*item));
		item->cell.reset();
	}
	else
	{
		const SharedCell &cell = cells[getCellId(Traits::gridPosition(*item))];
		Traits::cellItems(*cell).add(item, getItemSummary<Traits>(*item));
		item->cell = cell;
	}
}

template<typename Traits>
void Grid::removeItem(const typename Traits::SharedItem &item, bool reassign)
{
	bool found = false;
	if (item->cell)
	{
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(item->cell->cellId);
		if (c != cells.end() && Traits::cellItems(*c->second).remove(item))
		{
			eraseCellIfEmpty(c->second);
			found = true;
		}
	}
	else
	{
		found = Traits::cellItems(*globalCell).remove(item);
	}
	if (!found)
	{
		return;
	}
	if (reassign)
	{
		addItem<Traits>(item);
	}
	else
	{
		Traits::onRemovedFromGrid(item);
	}
}

template<typename Traits>
void Grid::refreshItemSummary(const typename Traits::SharedItem &item)
{
	if constexpr (Traits::summarized)
	{
		Streaming::CellItemList<typename Traits::ItemType> &cellItems = item->cell ? Traits::cellItems(*item->cell) : Traits::cellItems(*globalCell);
		cellItems.updateSummary(item, Streaming::summarizeItem<Traits>(*item));
	}
}

template<typename Traits>
static void refreshItemSummaryById(Grid &grid, int id)
{
	typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator i = Traits::items().find(id);
	if (i != Traits::items().end())
	{
		grid.refreshItemSummary<Traits>(i->second);
	}
}

template<typename Traits>
static void refreshAllItemSummariesOfType(Grid &grid)
{
	for (typename std::unordered_map<int, typename Traits::SharedItem>::const_iterator i = Traits::items().begin(); i != Traits::items().end(); ++i)
	{
		grid.refreshItemSummary<Traits>(i->second);
	}
}

void Grid::refreshItemSummary(int type, int id)
{
	switch (type)
	{
		case STREAMER_TYPE_OBJECT:
		{
			refreshItemSummaryById<Streaming::ObjectTraits>(*this, id);
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			refreshItemSummaryById<Streaming::PickupTraits>(*this, id);
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			refreshItemSummaryById<Streaming::MapIconTraits>(*this, id);
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			refreshItemSummaryById<Streaming::TextLabelTraits>(*this, id);
			break;
		}
	}
}

void Grid::refreshAllItemSummaries(int type)
{
	switch (type)
	{
		case STREAMER_TYPE_OBJECT:
		{
			refreshAllItemSummariesOfType<Streaming::ObjectTraits>(*this);
			break;
		}
		case STREAMER_TYPE_PICKUP:
		{
			refreshAllItemSummariesOfType<Streaming::PickupTraits>(*this);
			break;
		}
		case STREAMER_TYPE_MAP_ICON:
		{
			refreshAllItemSummariesOfType<Streaming::MapIconTraits>(*this);
			break;
		}
		case STREAMER_TYPE_3D_TEXT_LABEL:
		{
			refreshAllItemSummariesOfType<Streaming::TextLabelTraits>(*this);
			break;
		}
	}
}

ScopedItemSummaryRefresh::ScopedItemSummaryRefresh(int type) : type(type), id(0), all(true) {}

ScopedItemSummaryRefresh::ScopedItemSummaryRefresh(int type, int id) : type(type), id(id), all(false) {}

ScopedItemSummaryRefresh::~ScopedItemSummaryRefresh()
{
	if (all)
	{
		core->getGrid()->refreshAllItemSummaries(type);
	}
	else
	{
		core->getGrid()->refreshItemSummary(type, id);
	}
}

void Grid::addActor(const Item::SharedActor &actor)
{
	addItem<Streaming::ActorTraits>(actor);
}

void Grid::removeActor(const Item::SharedActor &actor, bool reassign)
{
	removeItem<Streaming::ActorTraits>(actor, reassign);
}

void Grid::addCheckpoint(const Item::SharedCheckpoint &checkpoint)
{
	addItem<Streaming::CheckpointTraits>(checkpoint);
}

void Grid::removeCheckpoint(const Item::SharedCheckpoint &checkpoint, bool reassign)
{
	removeItem<Streaming::CheckpointTraits>(checkpoint, reassign);
}

void Grid::addMapIcon(const Item::SharedMapIcon &mapIcon)
{
	addItem<Streaming::MapIconTraits>(mapIcon);
}

void Grid::removeMapIcon(const Item::SharedMapIcon &mapIcon, bool reassign)
{
	removeItem<Streaming::MapIconTraits>(mapIcon, reassign);
}

void Grid::addObject(const Item::SharedObject &object)
{
	addItem<Streaming::ObjectTraits>(object);
}

void Grid::removeObject(const Item::SharedObject &object, bool reassign)
{
	removeItem<Streaming::ObjectTraits>(object, reassign);
}

void Grid::addPickup(const Item::SharedPickup &pickup)
{
	addItem<Streaming::PickupTraits>(pickup);
}

void Grid::removePickup(const Item::SharedPickup &pickup, bool reassign)
{
	removeItem<Streaming::PickupTraits>(pickup, reassign);
}

void Grid::addRaceCheckpoint(const Item::SharedRaceCheckpoint &raceCheckpoint)
{
	addItem<Streaming::RaceCheckpointTraits>(raceCheckpoint);
}

void Grid::removeRaceCheckpoint(const Item::SharedRaceCheckpoint &raceCheckpoint, bool reassign)
{
	removeItem<Streaming::RaceCheckpointTraits>(raceCheckpoint, reassign);
}

void Grid::addTextLabel(const Item::SharedTextLabel &textLabel)
{
	addItem<Streaming::TextLabelTraits>(textLabel);
}

void Grid::removeTextLabel(const Item::SharedTextLabel &textLabel, bool reassign)
{
	removeItem<Streaming::TextLabelTraits>(textLabel, reassign);
}

Eigen::Vector2f Grid::getAreaCentroid(const Item::SharedArea &area)
{
	const std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> &position = area->attach ? area->attach->position : area->position;
	Eigen::Vector2f centroid = Eigen::Vector2f::Zero();
	switch (area->type)
	{
		case STREAMER_AREA_TYPE_CIRCLE:
		case STREAMER_AREA_TYPE_CYLINDER:
		{
			centroid = std::get<Eigen::Vector2f>(position);
			break;
		}
		case STREAMER_AREA_TYPE_SPHERE:
		{
			centroid = Eigen::Vector2f(std::get<Eigen::Vector3f>(position)[0], std::get<Eigen::Vector3f>(position)[1]);
			break;
		}
		case STREAMER_AREA_TYPE_RECTANGLE:
		{
			boost::geometry::centroid(std::get<Box2d>(position), centroid);
			break;
		}
		case STREAMER_AREA_TYPE_CUBOID:
		{
			Eigen::Vector3f point = boost::geometry::return_centroid<Eigen::Vector3f>(std::get<Box3d>(position));
			centroid = Eigen::Vector2f(point[0], point[1]);
			break;
		}
		case STREAMER_AREA_TYPE_POLYGON:
		{
			boost::geometry::centroid(std::get<Polygon2d>(position), centroid);
			break;
		}
	}
	return centroid;
}

void Grid::addArea(const Item::SharedArea &area)
{
	if (area->attach)
	{
		area->attach->sourceKnown = false;
	}
	Utility::updateAreaBounds(area);
	if (area->comparableSize > cellDistance)
	{
		globalCell->areas.add(area);
		area->cell.reset();
	}
	else
	{
		const SharedCell &cell = cells[getCellId(getAreaCentroid(area))];
		cell->areas.add(area);
		area->cell = cell;
	}
}

void Grid::removeArea(const Item::SharedArea &area, bool reassign)
{
	bool found = false;
	if (area->cell)
	{
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(area->cell->cellId);
		if (c != cells.end() && c->second->areas.remove(area))
		{
			eraseCellIfEmpty(c->second);
			found = true;
		}
	}
	else
	{
		found = globalCell->areas.remove(area);
	}
	if (!found)
	{
		return;
	}
	if (reassign)
	{
		addArea(area);
	}
	else if (area->attach)
	{
		core->getStreamer()->attachedAreas.erase(area);
	}
}

void Grid::rebuildGrid()
{
	cells.clear();
	globalCell = std::make_shared<Cell>();
	calculateTranslationMatrix();
	for (std::unordered_map<int, Item::SharedActor>::iterator a = core->getData()->actors.begin(); a != core->getData()->actors.end(); ++a)
	{
		addActor(a->second);
	}
	for (std::unordered_map<int, Item::SharedArea>::iterator a = core->getData()->areas.begin(); a != core->getData()->areas.end(); ++a)
	{
		addArea(a->second);
	}
	for (std::unordered_map<int, Item::SharedCheckpoint>::iterator c = core->getData()->checkpoints.begin(); c != core->getData()->checkpoints.end(); ++c)
	{
		addCheckpoint(c->second);
	}
	for (std::unordered_map<int, Item::SharedMapIcon>::iterator m = core->getData()->mapIcons.begin(); m != core->getData()->mapIcons.end(); ++m)
	{
		addMapIcon(m->second);
	}
	for (std::unordered_map<int, Item::SharedObject>::iterator o = core->getData()->objects.begin(); o != core->getData()->objects.end(); ++o)
	{
		addObject(o->second);
	}
	for (std::unordered_map<int, Item::SharedPickup>::iterator p = core->getData()->pickups.begin(); p != core->getData()->pickups.end(); ++p)
	{
		addPickup(p->second);
	}
	for (std::unordered_map<int, Item::SharedRaceCheckpoint>::iterator r = core->getData()->raceCheckpoints.begin(); r != core->getData()->raceCheckpoints.end(); ++r)
	{
		addRaceCheckpoint(r->second);
	}
	for (std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.begin(); t != core->getData()->textLabels.end(); ++t)
	{
		addTextLabel(t->second);
	}
}

CellId Grid::getCellId(const Eigen::Vector2f &position, bool insert)
{
	static Box2d box;
	box.min_corner()[0] = std::floor((position[0] / cellSize)) * cellSize;
	box.min_corner()[1] = std::floor((position[1] / cellSize)) * cellSize;
	box.max_corner()[0] = box.min_corner()[0] + cellSize;
	box.max_corner()[1] = box.min_corner()[1] + cellSize;
	Eigen::Vector2f centroid = boost::geometry::return_centroid<Eigen::Vector2f>(box);
	CellId cellId = std::make_pair(static_cast<int>(centroid[0]), static_cast<int>(centroid[1]));
	if (insert)
	{
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(cellId);
		if (c == cells.end())
		{
			cells[cellId] = std::make_shared<Cell>(cellId);
		}
	}
	return cellId;
}

void Grid::findAllCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells)
{
	for (int i = 0; i < translationMatrix.cols(); ++i)
	{
		Eigen::Vector2f position = Eigen::Vector2f(player.position[0], player.position[1]) + translationMatrix.col(i);
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(getCellId(position, false));
		if (c != cells.end())
		{
			playerCells.push_back(c->second);
		}
	}
	playerCells.push_back(globalCell);
}

void Grid::findMinimalCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells)
{
	for (int i = 0; i < translationMatrix.cols(); ++i)
	{
		Eigen::Vector2f position = Eigen::Vector2f(player.position[0], player.position[1]) + translationMatrix.col(i);
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(getCellId(position, false));
		if (c != cells.end())
		{
			playerCells.push_back(c->second);
		}
	}
	playerCells.push_back(globalCell);
}

void Grid::findMinimalCellsForPoint(const Eigen::Vector2f &point, std::vector<SharedCell> &pointCells)
{
	for (int i = 0; i < translationMatrix.cols(); ++i)
	{
		Eigen::Vector2f position = point + translationMatrix.col(i);
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(getCellId(position, false));
		if (c != cells.end())
		{
			pointCells.push_back(c->second);
		}
	}
	pointCells.push_back(globalCell);
}

void Grid::findMinimalCellsForPoint(const Eigen::Vector2f &point, std::vector<SharedCell> &pointCells, float range)
{
	for (std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.begin(); c != cells.end(); ++c)
	{
		Eigen::Vector2f corner(static_cast<float>(c->first.first) - (cellSize / 2.0f), static_cast<float>(c->first.second) - (cellSize / 2.0f));
		Eigen::Vector2f delta(point[0] - std::max(corner[0], std::min(point[0], corner[0] + cellSize)), point[1] - std::max(corner[1], std::min(point[1], corner[1] + cellSize)));
		if (((delta[0] * delta[0]) + (delta[1] * delta[1])) < range)
		{
			pointCells.push_back(c->second);
		}
	}
	pointCells.push_back(globalCell);
}

template void Grid::removeItem<Streaming::MapIconTraits>(const Item::SharedMapIcon &item, bool reassign);
template void Grid::removeItem<Streaming::ObjectTraits>(const Item::SharedObject &item, bool reassign);
template void Grid::removeItem<Streaming::PickupTraits>(const Item::SharedPickup &item, bool reassign);
template void Grid::removeItem<Streaming::TextLabelTraits>(const Item::SharedTextLabel &item, bool reassign);
template void Grid::refreshItemSummary<Streaming::ObjectTraits>(const Item::SharedObject &item);
