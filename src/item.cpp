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

#include "item.h"
#include "identifier.h"

Identifier Item::Area::identifier;
Identifier Item::Checkpoint::identifier;
Identifier Item::MapIcon::identifier;
Identifier Item::Object::identifier;
Identifier Item::Pickup::identifier;
Identifier Item::RaceCheckpoint::identifier;
Identifier Item::TextLabel::identifier;
Identifier Item::Actor::identifier;

Item::Area::Area() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	spectateMode = true;
	boundsMax.fill(-std::numeric_limits<float>::infinity());
	boundsMin.fill(std::numeric_limits<float>::infinity());
}
Item::Area::Attach::Attach() : references(0), sourceKnown(false)
{
	positionOffset.setZero();
}
Item::Checkpoint::Checkpoint() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	streamCallbacks = false;
}
Item::MapIcon::MapIcon() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	streamCallbacks = false;
}
Item::Object::Object() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0), unreliableUpdates(false)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	noCameraCollision = false;
	streamCallbacks = false;
}
Item::Object::Attach::Attach() : references(0) {}
Item::Object::Material::Main::Main() : references(0) {}
Item::Object::Material::Text::Text() : references(0) {}
Item::Object::Move::Move() : references(0) {}
Item::Pickup::Pickup() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	streamCallbacks = false;
}
Item::RaceCheckpoint::RaceCheckpoint() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	streamCallbacks = false;
}
Item::TextLabel::TextLabel() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
	streamCallbacks = false;
}
Item::TextLabel::Attach::Attach() : references(0) {}
Item::Actor::Actor() : cellIndex(Streaming::INVALID_CELL_INDEX), references(0)
{
	comparableStreamDistance = 0.0f;
	inverseAreaChecking = false;
	originalComparableStreamDistance = -1.0f;
	positionOffset.setZero();
	streamDistance = 0.0f;
}
Item::Actor::Anim::Anim() : references(0) {}
