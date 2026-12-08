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

cell AMX_NATIVE_CALL Natives::CreateDynamicActor(AMX *amx, cell *params)
{
	CHECK_PARAMS(13);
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
	Utility::setItemFilters(*actor, params[8], params[9], params[10], params[12]);
	Utility::ensureAnyWorld(actor->worlds);
	Utility::setItemStreamDistance(*actor, amx_ctof(params[11]));
	actor->priority = static_cast<int>(params[13]);
	return Utility::registerItem<STREAMER_TYPE_ACTOR>(actor);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamicActor(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::destroyItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamicActor(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsDynamicActorStreamedIn(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[2]));
	if (!p)
	{
		return 0;
	}
	int actorId = static_cast<int>(params[1]);

	if (core->getData()->actors.find(actorId) != core->getData()->actors.end())
	{
		const int internalId = Utility::findPlayerInternalActor(actorId, *p);
		if (internalId == INVALID_ACTOR_ID)
		{
			return 0;
		}
		return ompgdk::IsActorStreamedIn(internalId, p->playerId);
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::GetDynamicActorVirtualWorld(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	return Utility::getFirstValueInContainer(a->worlds);
}

cell AMX_NATIVE_CALL Natives::SetDynamicActorVirtualWorld(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	Utility::setFirstValueInContainer(a->worlds, static_cast<int>(params[2]));
	Utility::ensureAnyWorld(a->worlds);

	for (std::unordered_set<int>::const_iterator w = a->worlds.begin(); w != a->worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(a->actorId, *w));
		if (i != core->getData()->internalActors.end())
		{
			ompgdk::SetActorVirtualWorld(i->second, *w);
		}
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicActorAnimation(AMX *amx, cell *params)
{
	CHECK_PARAMS(11);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	if (a->anim)
	{
		Utility::convertStringToNativeString(amx, params[2], params[10], a->anim->lib);
		Utility::convertStringToNativeString(amx, params[3], params[11], a->anim->name);
		Utility::storeFloatInNative(amx, params[4], a->anim->delta);
		Utility::storeIntegerInNative(amx, params[5], a->anim->loop != 0);
		Utility::storeIntegerInNative(amx, params[6], a->anim->lockx != 0);
		Utility::storeIntegerInNative(amx, params[7], a->anim->locky != 0);
		Utility::storeIntegerInNative(amx, params[8], a->anim->freeze != 0);
		Utility::storeIntegerInNative(amx, params[9], a->anim->time);
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::ApplyDynamicActorAnimation(AMX *amx, cell *params)
{
	CHECK_PARAMS(9);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	a->anim = std::make_shared<Item::Actor::Anim>();
	a->anim->lib = Utility::convertNativeStringToString(amx, params[2]);
	a->anim->name = Utility::convertNativeStringToString(amx, params[3]);
	a->anim->delta = amx_ctof(params[4]);
	a->anim->loop = static_cast<int>(params[5]) != 0;
	a->anim->lockx = static_cast<int>(params[6]) != 0;
	a->anim->locky = static_cast<int>(params[7]) != 0;
	a->anim->freeze = static_cast<int>(params[8]) != 0;
	a->anim->time = static_cast<int>(params[9]);

	for (std::unordered_set<int>::const_iterator w = a->worlds.begin(); w != a->worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(a->actorId, *w));
		if (i != core->getData()->internalActors.end())
		{
			ompgdk::ApplyActorAnimation(i->second, a->anim->lib.c_str(), a->anim->name.c_str(), a->anim->delta, a->anim->loop, a->anim->lockx, a->anim->locky, a->anim->freeze, a->anim->time);
		}
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::ClearDynamicActorAnimations(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	a->anim = NULL;

	for (std::unordered_set<int>::const_iterator w = a->worlds.begin(); w != a->worlds.end(); ++w)
	{
		std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.find(std::make_pair(a->actorId, *w));
		if (i != core->getData()->internalActors.end())
		{
			ompgdk::ClearActorAnimations(i->second);
		}
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicActorFacingAngle(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	Utility::storeFloatInNative(amx, params[2], a->rotation);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicActorFacingAngle(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	a->rotation = amx_ctof(params[2]);

	Utility::recreateInternalActors(*a);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicActorPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	Utility::storeFloatInNative(amx, params[2], a->position[0]);
	Utility::storeFloatInNative(amx, params[3], a->position[1]);
	Utility::storeFloatInNative(amx, params[4], a->position[2]);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicActorPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	const Eigen::Vector3f position = a->position;
	a->position[0] = amx_ctof(params[2]);
	a->position[1] = amx_ctof(params[3]);
	a->position[2] = amx_ctof(params[4]);
	if ((position[0] != a->position[0] || position[1] != a->position[1]) && a->cell)
	{
		core->getGrid()->removeActor(a, true);
	}
	Utility::sendInternalActorsPosition(*a);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicActorHealth(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	Utility::storeFloatInNative(amx, params[2], a->health);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicActorHealth(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	int actorId = static_cast<int>(params[1]);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(actorId);
	if (!a)
	{
		return 0;
	}
	a->health = amx_ctof(params[2]);

	Utility::sendInternalActorsHealth(*a);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicActorInvulnerable(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	int actorId = static_cast<int>(params[1]);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(actorId);
	if (!a)
	{
		return 0;
	}
	a->invulnerable = static_cast<int>(params[2]) != 0;

	Utility::recreateInternalActors(*a);
	return 1;
}

cell AMX_NATIVE_CALL Natives::IsDynamicActorInvulnerable(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedActor &a = Utility::findItem<STREAMER_TYPE_ACTOR>(static_cast<int>(params[1]));
	if (!a)
	{
		return 0;
	}
	return a->invulnerable;
}

cell AMX_NATIVE_CALL Natives::GetPlayerTargetDynamicActor(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return INVALID_STREAMER_ID;
	}
	int actorid = ompgdk::GetPlayerTargetActor(p->playerId);
	if (actorid != INVALID_ACTOR_ID)
	{
		for (std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin(); i != core->getData()->internalActors.end(); ++i)
		{
			if (i->second == actorid)
			{
				return i->first.first;
			}
		}
	}
	return INVALID_STREAMER_ID;
}

cell AMX_NATIVE_CALL Natives::GetPlayerCameraTargetDynActor(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return INVALID_STREAMER_ID;
	}
	int actorid = ompgdk::GetPlayerCameraTargetActor(p->playerId);
	if (actorid != INVALID_ACTOR_ID)
	{
		for (std::unordered_map<std::pair<int, int>, int, pair_hash>::iterator i = core->getData()->internalActors.begin(); i != core->getData()->internalActors.end(); ++i)
		{
			if (i->second == actorid)
			{
				return i->first.first;
			}
		}
	}
	return INVALID_STREAMER_ID;
}
