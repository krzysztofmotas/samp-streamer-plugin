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

#ifndef GRID_H
#define GRID_H

#include "cell.h"

class Grid
{
public:
	Grid();

	void addActor(const Item::SharedActor &actor);
	void addArea(const Item::SharedArea &area);
	Eigen::Vector2f getAreaCentroid(const Item::SharedArea &area);
	void addCheckpoint(const Item::SharedCheckpoint &checkpoint);
	void addMapIcon(const Item::SharedMapIcon &mapIcon);
	void addObject(const Item::SharedObject &object);
	void addPickup(const Item::SharedPickup &pickup);
	void addRaceCheckpoint(const Item::SharedRaceCheckpoint &raceCheckpoint);
	void addTextLabel(const Item::SharedTextLabel &textLabel);

	inline float getCellSize()
	{
		return cellSize;
	}

	inline float getCellDistance()
	{
		return cellDistance;
	}

	inline void setCellSize(float size)
	{
		cellSize = size;
	}

	inline void setCellDistance(float distance)
	{
		cellDistance = distance;
		comparableCellDistance = distance * distance;
	}

	void rebuildGrid();

	template<typename Traits>
	void addItem(const typename Traits::SharedItem &item);

	template<typename Traits>
	void removeItem(const typename Traits::SharedItem &item, bool reassign);

	template<typename Traits>
	void refreshItemSummary(const typename Traits::SharedItem &item);

	void refreshItemSummary(int type, int id);
	void refreshAllItemSummaries(int type);

	void removeActor(const Item::SharedActor &actor, bool reassign = false);
	void removeArea(const Item::SharedArea &area, bool reassign = false);
	void removeCheckpoint(const Item::SharedCheckpoint &checkpoint, bool reassign = false);
	void removeMapIcon(const Item::SharedMapIcon &mapIcon, bool reassign = false);
	void removeObject(const Item::SharedObject &object, bool reassign = false);
	void removePickup(const Item::SharedPickup &pickup, bool reassign = false);
	void removeRaceCheckpoint(const Item::SharedRaceCheckpoint &raceCheckpoint, bool reassign = false);
	void removeTextLabel(const Item::SharedTextLabel &textLabel, bool reassign = false);

	void findAllCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells);
	void findMinimalCellsForPlayer(Player &player, std::vector<SharedCell> &playerCells);
	void findMinimalCellsForPoint(const Eigen::Vector2f &point, std::vector<SharedCell> &pointCells);
	void findMinimalCellsForPoint(const Eigen::Vector2f &point, std::vector<SharedCell> &pointCells, float range);

	inline bool hasCellChanged(const SharedCell &cell, const Eigen::Vector2f &position)
	{
		return getCellId(position, false) != cell->cellId;
	}
private:
	float cellDistance;
	float cellSize;
	float comparableCellDistance;
	SharedCell globalCell;

	std::unordered_map<CellId, SharedCell, pair_hash> cells;
	Eigen::Matrix<float, 2, 9> translationMatrix;

	inline void calculateTranslationMatrix()
	{
		translationMatrix << 0.0f, 0.0f, cellSize, cellSize, cellSize * -1.0f, 0.0f, cellSize * -1.0f, cellSize, cellSize * -1.0f,
		                     0.0f, cellSize, 0.0f, cellSize, 0.0f, cellSize * -1.0f, cellSize, cellSize * -1.0f, cellSize * -1.0f;
	}

	inline void eraseCellIfEmpty(const SharedCell &passedCell)
	{
		if (passedCell->areas.empty() && passedCell->checkpoints.empty() && passedCell->mapIcons.empty() && passedCell->objects.empty() && passedCell->pickups.empty() && passedCell->raceCheckpoints.empty() && passedCell->textLabels.empty() && passedCell->actors.empty())
		{
			cells.erase(passedCell->cellId);
		}
	}

	CellId getCellId(const Eigen::Vector2f &position, bool insert = true);

};

class ScopedItemSummaryRefresh
{
public:
	explicit ScopedItemSummaryRefresh(int type);
	ScopedItemSummaryRefresh(int type, int id);
	~ScopedItemSummaryRefresh();

private:
	int type;
	int id;
	bool all;
};

#endif
