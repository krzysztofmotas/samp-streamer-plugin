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
void Grid::addItem(const typename Traits::SharedItem &item)
{
	if (item->comparableStreamDistance > cellDistance || item->comparableStreamDistance < STREAMER_STATIC_DISTANCE_CUTOFF)
	{
		Traits::cellItems(*globalCell).add(item);
		item->cell.reset();
	}
	else
	{
		const SharedCell &cell = cells[getCellId(Traits::gridPosition(*item))];
		Traits::cellItems(*cell).add(item);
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

void Grid::addArea(const Item::SharedArea &area)
{
	if (area->comparableSize > cellDistance)
	{
		globalCell->areas.insert(std::make_pair(area->areaId, area));
		area->cell.reset();
	}
	else
	{
		Eigen::Vector2f centroid = Eigen::Vector2f::Zero();
		std::variant<Polygon2d, Box2d, Box3d, Eigen::Vector2f, Eigen::Vector3f> position;
		if (area->attach)
		{
			position = area->attach->position;
		}
		else
		{
			position = area->position;
		}
		switch (area->type)
		{
			case STREAMER_AREA_TYPE_CIRCLE:
			case STREAMER_AREA_TYPE_CYLINDER:
			{
				centroid = Eigen::Vector2f(std::get<Eigen::Vector2f>(position));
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
		CellId cellId = getCellId(centroid);
		cells[cellId]->areas.insert(std::make_pair(area->areaId, area));
		area->cell = cells[cellId];
	}
}

void Grid::removeArea(const Item::SharedArea &area, bool reassign)
{
	bool found = false;
	if (area->cell)
	{
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(area->cell->cellId);
		if (c != cells.end())
		{
			std::unordered_map<int, Item::SharedArea>::iterator a = c->second->areas.find(area->areaId);
			if (a != c->second->areas.end())
			{
				c->second->areas.erase(a);
				eraseCellIfEmpty(c->second);
				found = true;
			}
		}
	}
	else
	{
		std::unordered_map<int, Item::SharedArea>::iterator a = globalCell->areas.find(area->areaId);
		if (a != globalCell->areas.end())
		{
			globalCell->areas.erase(a);
			found = true;
		}
	}
	if (found)
	{
		if (reassign)
		{
			addArea(area);
		}
		else
		{
			if (area->attach)
			{
				core->getStreamer()->attachedAreas.erase(area);
			}
		}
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

void Grid::processDiscoveredCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells, const Streaming::CellIdSet &discoveredCells)
{
	if (player.enabledItems[STREAMER_TYPE_AREA])
	{
		playerCells.push_back(std::make_shared<Cell>());
		std::unordered_map<int, Item::SharedArea>::iterator a = player.visibleCell->areas.begin();
		while (a != player.visibleCell->areas.end())
		{
			if (a->second->cell)
			{
				if (discoveredCells.contains(a->second->cell->cellId))
				{
					a = player.visibleCell->areas.erase(a);
				}
				else
				{
					++a;
				}
			}
			else
			{
				a = player.visibleCell->areas.erase(a);
			}
		}
		playerCells.back()->areas.swap(player.visibleCell->areas);
	}
}

void Grid::findAllCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells)
{
	Streaming::CellIdSet discoveredCells;
	for (int i = 0; i < translationMatrix.cols(); ++i)
	{
		Eigen::Vector2f position = Eigen::Vector2f(player.position[0], player.position[1]) + translationMatrix.col(i);
		std::unordered_map<CellId, SharedCell, pair_hash>::iterator c = cells.find(getCellId(position, false));
		if (c != cells.end())
		{
			discoveredCells.insert(c->first);
			playerCells.push_back(c->second);
		}
	}
	processDiscoveredCellsForPlayer(player, playerCells, discoveredCells);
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
