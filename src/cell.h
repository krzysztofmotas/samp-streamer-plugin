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

#ifndef CELL_H
#define CELL_H

#include "item.h"
#include "streaming/cell-item-list.h"

class Cell
{
public:
	Cell();
	Cell(CellId cellId);

	CellId cellId;
	int references;

	std::unordered_map<int, Item::SharedArea> areas;

	Streaming::CellItemList<Item::Actor> actors;
	Streaming::CellItemList<Item::Checkpoint> checkpoints;
	Streaming::CellItemList<Item::MapIcon> mapIcons;
	Streaming::CellItemList<Item::Object> objects;
	Streaming::CellItemList<Item::Pickup> pickups;
	Streaming::CellItemList<Item::RaceCheckpoint> raceCheckpoints;
	Streaming::CellItemList<Item::TextLabel> textLabels;
};

#endif
