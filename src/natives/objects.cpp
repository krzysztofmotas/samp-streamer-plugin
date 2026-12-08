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
#include "../streaming/item-traits.h"
#include "../utility.h"
#include "../utility/item-lookup.h"

static int findOrStreamPlayerObject(Player &player, int objectId, bool makeStatic)
{
	std::unordered_map<int, int>::iterator i = player.internalObjects.find(objectId);
	if (i != player.internalObjects.end())
	{
		return i->second;
	}
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(objectId);
	if (o)
	{
		if (makeStatic)
		{
			Utility::setItemStatic(*o, true);
		}
		player.position = o->position;
		core->getStreamer()->startManualUpdate(player, STREAMER_TYPE_OBJECT);
	}
	i = player.internalObjects.find(objectId);
	return i != player.internalObjects.end() ? i->second : INVALID_OBJECT_ID;
}

static bool startObjectAttach(const Item::SharedObject &object, const cell *params, const char *native)
{
	if (object->move)
	{
		Utility::logError("%s: Object is currently moving and must be stopped first.", native);
		return false;
	}
	object->attach = std::make_shared<Item::Object::Attach>();
	object->attach->object = INVALID_STREAMER_ID;
	object->attach->player = INVALID_PLAYER_ID;
	object->attach->vehicle = INVALID_VEHICLE_ID;
	object->attach->positionOffset = Utility::readVector3(params, 3);
	object->attach->rotation = Utility::readVector3(params, 6);
	return true;
}

static void finishObjectAttach(const Item::SharedObject &object, bool attached)
{
	if (attached)
	{
		core->getStreamer()->attachedObjects.insert(object);
		return;
	}
	object->attach.reset();
	core->getStreamer()->attachedObjects.erase(object);
	core->getGrid()->removeObject(object, true);
}

static Item::Object::Material *findMaterial(Item::Object &object, int index)
{
	std::unordered_map<int, Item::Object::Material>::iterator m = object.materials.find(index);
	return m != object.materials.end() ? &m->second : nullptr;
}

cell AMX_NATIVE_CALL Natives::CreateDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(14);
	if (!Utility::canCreateItem<STREAMER_TYPE_OBJECT>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedObject object = Utility::newItem<STREAMER_TYPE_OBJECT>(amx);
	object->modelId = static_cast<int>(params[1]);
	object->position = Utility::readVector3(params, 2);
	object->rotation = Utility::readVector3(params, 5);
	Utility::setItemFilters(*object, params[8], params[9], params[10], params[13]);
	Utility::setItemStreamDistance(*object, amx_ctof(params[11]));
	object->drawDistance = amx_ctof(params[12]);
	object->priority = static_cast<int>(params[14]);
	return Utility::registerItem<STREAMER_TYPE_OBJECT>(object);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::destroyItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	if (o->move)
	{
		core->getStreamer()->processActiveItems();
	}
	Utility::storeFloatInNative(amx, params[2], o->position[0]);
	Utility::storeFloatInNative(amx, params[3], o->position[1]);
	Utility::storeFloatInNative(amx, params[4], o->position[2]);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectPos(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	Utility::setObjectPosition(o, Utility::readVector3(params, 2));
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectRot(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	if (o->move)
	{
		core->getStreamer()->processActiveItems();
	}
	Utility::storeFloatInNative(amx, params[2], o->rotation[0]);
	Utility::storeFloatInNative(amx, params[3], o->rotation[1]);
	Utility::storeFloatInNative(amx, params[4], o->rotation[2]);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectRot(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	o->rotation = Utility::readVector3(params, 2);
	Utility::sendObjectRotation(*o);
	if (o->move)
	{
		Utility::restartObjectMoveRotation(*o);
	}
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectNoCameraCol(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	return o->noCameraCollision != 0;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectNoCameraCol(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	o->noCameraCollision = true;
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		ompgdk::SetPlayerObjectNoCameraCol(player.playerId, internalId);
	});
	return 1;
}

cell AMX_NATIVE_CALL Natives::MoveDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const float speed = amx_ctof(params[5]);
	if (!speed)
	{
		return 0;
	}
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	if (o->attach)
	{
		Utility::logError("MoveDynamicObject: Object is currently attached and cannot be moved.");
		return 0;
	}
	o->move = std::make_shared<Item::Object::Move>();
	std::get<0>(o->move->position) = Utility::readVector3(params, 2);
	std::get<0>(o->move->rotation) = Utility::readVector3(params, 6);
	o->move->speed = speed;
	Utility::restartObjectMove(*o);
	const bool rotating = Utility::hasMoveRotation(*o->move);
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		if (o->unreliableUpdates)
		{
			core->getUnreliableUpdates()->begin(player.playerId, true);
		}
		ompgdk::StopPlayerObject(player.playerId, internalId);
		ompgdk::MovePlayerObject(player.playerId, internalId, std::get<0>(o->move->position)[0], std::get<0>(o->move->position)[1], std::get<0>(o->move->position)[2], o->move->speed, std::get<0>(o->move->rotation)[0], std::get<0>(o->move->rotation)[1], std::get<0>(o->move->rotation)[2]);
		if (o->unreliableUpdates)
		{
			core->getUnreliableUpdates()->finishMove(player, o->objectId, rotating);
		}
	});
	core->getStreamer()->movingObjects.insert(o);
	return static_cast<cell>(o->move->duration);
}

cell AMX_NATIVE_CALL Natives::StopDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o || !o->move)
	{
		return 0;
	}
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		ompgdk::StopPlayerObject(player.playerId, internalId);
	});
	o->move.reset();
	core->getStreamer()->movingObjects.erase(o);
	return 1;
}

cell AMX_NATIVE_CALL Natives::IsDynamicObjectMoving(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	return static_cast<cell>(o && o->move);
}

cell AMX_NATIVE_CALL Natives::AttachCameraToDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	int internalId = findOrStreamPlayerObject(*p, static_cast<int>(params[2]), false);
	if (internalId == INVALID_OBJECT_ID)
	{
		return 0;
	}
	ompgdk::AttachCameraToPlayerObject(p->playerId, internalId);
	return 1;
}

cell AMX_NATIVE_CALL Natives::AttachDynamicObjectToObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(9);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o || !startObjectAttach(o, params, "AttachDynamicObjectToObject"))
	{
		return 0;
	}
	o->attach->object = static_cast<int>(params[2]);
	o->attach->syncRotation = static_cast<int>(params[9]) != 0;
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		std::unordered_map<int, int>::iterator j = player.internalObjects.find(o->attach->object);
		if (j != player.internalObjects.end())
		{
			ompgdk::AttachPlayerObjectToObject(player.playerId, internalId, j->second, o->attach->positionOffset[0], o->attach->positionOffset[1], o->attach->positionOffset[2], o->attach->rotation[0], o->attach->rotation[1], o->attach->rotation[2], o->attach->syncRotation);
			Streaming::ObjectTraits::sendMaterials(player, internalId, *o);
		}
	});
	const bool attached = o->attach->object != INVALID_STREAMER_ID;
	if (attached)
	{
		Utility::extendAttachedObjectStreamDistance(*o);
	}
	else
	{
		Utility::restoreObjectStreamDistance(*o);
	}
	finishObjectAttach(o, attached);
	return 1;
}

cell AMX_NATIVE_CALL Natives::AttachDynamicObjectToPlayer(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o || !startObjectAttach(o, params, "AttachDynamicObjectToPlayer"))
	{
		return 0;
	}
	o->attach->player = static_cast<int>(params[2]);
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		ompgdk::AttachPlayerObjectToPlayer(player.playerId, internalId, o->attach->player, o->attach->positionOffset[0], o->attach->positionOffset[1], o->attach->positionOffset[2], o->attach->rotation[0], o->attach->rotation[1], o->attach->rotation[2]);
		Streaming::ObjectTraits::sendMaterials(player, internalId, *o);
	});
	finishObjectAttach(o, o->attach->player != INVALID_PLAYER_ID);
	return 1;
}

cell AMX_NATIVE_CALL Natives::AttachDynamicObjectToVehicle(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[1]));
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o || !startObjectAttach(o, params, "AttachDynamicObjectToVehicle"))
	{
		return 0;
	}
	o->attach->vehicle = static_cast<int>(params[2]);
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		ompgdk::AttachPlayerObjectToVehicle(player.playerId, internalId, o->attach->vehicle, o->attach->positionOffset[0], o->attach->positionOffset[1], o->attach->positionOffset[2], o->attach->rotation[0], o->attach->rotation[1], o->attach->rotation[2]);
		Streaming::ObjectTraits::sendMaterials(player, internalId, *o);
	});
	finishObjectAttach(o, o->attach->vehicle != INVALID_VEHICLE_ID);
	return 1;
}

cell AMX_NATIVE_CALL Natives::EditDynamicObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	ScopedItemSummaryRefresh summaryRefresh(STREAMER_TYPE_OBJECT, static_cast<int>(params[2]));
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return 0;
	}
	int internalId = findOrStreamPlayerObject(*p, static_cast<int>(params[2]), true);
	if (internalId == INVALID_OBJECT_ID)
	{
		return 0;
	}
	ompgdk::EditPlayerObject(p->playerId, internalId);
	return 1;
}

cell AMX_NATIVE_CALL Natives::IsDynamicObjectMaterialUsed(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	const Item::Object::Material *m = findMaterial(*o, static_cast<int>(params[2]));
	return static_cast<cell>(m && m->main);
}

cell AMX_NATIVE_CALL Natives::RemoveDynamicObjectMaterial(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material *m = findMaterial(*o, index);
	if (!m)
	{
		return 0;
	}
	if (!m->main)
	{
		return 1;
	}
	m->main.reset();
	if (!m->text)
	{
		o->materials.erase(index);
	}
	Streaming::recreateForViewers<Streaming::ObjectTraits>(o);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectMaterial(AMX *amx, cell *params)
{
	CHECK_PARAMS(8);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	const Item::Object::Material *m = findMaterial(*o, static_cast<int>(params[2]));
	if (!m || !m->main)
	{
		return 0;
	}
	Utility::storeIntegerInNative(amx, params[3], m->main->modelId);
	Utility::convertStringToNativeString(amx, params[4], params[7], m->main->txdFileName);
	Utility::convertStringToNativeString(amx, params[5], params[8], m->main->textureName);
	Utility::storeIntegerInNative(amx, params[6], m->main->materialColor);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectMaterial(AMX *amx, cell *params)
{
	CHECK_PARAMS(6);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material &material = o->materials[index];
	material.main = std::make_shared<Item::Object::Material::Main>();
	material.main->modelId = static_cast<int>(params[3]);
	material.main->txdFileName = Utility::convertNativeStringToString(amx, params[4]);
	material.main->textureName = Utility::convertNativeStringToString(amx, params[5]);
	material.main->materialColor = static_cast<int>(params[6]);
	Utility::forEachViewer(&Player::internalObjects, o->objectId, [&](Player &player, int internalId)
	{
		ompgdk::SetPlayerObjectMaterial(player.playerId, internalId, index, material.main->modelId, material.main->txdFileName.c_str(), material.main->textureName.c_str(), material.main->materialColor);
	});
	material.text.reset();
	return 1;
}

cell AMX_NATIVE_CALL Natives::IsDynamicObjectMaterialTextUsed(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	const Item::Object::Material *m = findMaterial(*o, static_cast<int>(params[2]));
	return static_cast<cell>(m && m->text);
}

cell AMX_NATIVE_CALL Natives::RemoveDynamicObjectMaterialText(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material *m = findMaterial(*o, index);
	if (!m)
	{
		return 0;
	}
	if (!m->text)
	{
		return 1;
	}
	m->text.reset();
	if (!m->main)
	{
		o->materials.erase(index);
	}
	Streaming::recreateForViewers<Streaming::ObjectTraits>(o);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectMaterialText(AMX *amx, cell *params)
{
	CHECK_PARAMS(12);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	const Item::Object::Material *m = findMaterial(*o, static_cast<int>(params[2]));
	if (!m || !m->text)
	{
		return 0;
	}
	Utility::convertStringToNativeString(amx, params[3], params[11], m->text->materialText);
	Utility::storeIntegerInNative(amx, params[4], m->text->materialSize);
	Utility::convertStringToNativeString(amx, params[5], params[12], m->text->fontFace);
	Utility::storeIntegerInNative(amx, params[6], m->text->fontSize);
	Utility::storeIntegerInNative(amx, params[7], m->text->bold != 0);
	Utility::storeIntegerInNative(amx, params[8], m->text->fontColor);
	Utility::storeIntegerInNative(amx, params[9], m->text->backColor);
	Utility::storeIntegerInNative(amx, params[10], m->text->textAlignment);
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectMaterialText(AMX *amx, cell *params)
{
	CHECK_PARAMS(10);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material &material = o->materials[index];
	if (!material.text)
	{
		material.text = std::make_shared<Item::Object::Material::Text>();
	}
	material.text->materialText = Utility::convertNativeStringToString(amx, params[3]);
	material.text->materialSize = static_cast<int>(params[4]);
	material.text->fontFace = Utility::convertNativeStringToString(amx, params[5]);
	material.text->fontSize = static_cast<int>(params[6]);
	material.text->bold = static_cast<int>(params[7]) != 0;
	material.text->fontColor = static_cast<int>(params[8]);
	material.text->backColor = static_cast<int>(params[9]);
	material.text->textAlignment = static_cast<int>(params[10]);
	Utility::sendObjectMaterialText(*o, index);
	material.main.reset();
	return 1;
}

cell AMX_NATIVE_CALL Natives::SetDynamicObjectMaterialLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material *m = findMaterial(*o, index);
	if (!m || !m->text)
	{
		return 0;
	}
	int language = static_cast<int>(params[3]);
	m->text->languageTexts[language] = Utility::convertNativeStringToString(amx, params[4]);
	Utility::sendObjectMaterialLanguageText(*o, index, language);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamicObjectMaterialLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(5);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	const Item::Object::Material *m = findMaterial(*o, static_cast<int>(params[2]));
	if (!m || !m->text)
	{
		return 0;
	}
	int language = static_cast<int>(params[3]);
	Utility::convertStringToNativeString(amx, params[4], params[5], Utility::getMaterialTextForLanguage(m->text, language));
	return 1;
}

cell AMX_NATIVE_CALL Natives::RemoveDynamicObjectMaterialLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	const Item::SharedObject &o = Utility::findItem<STREAMER_TYPE_OBJECT>(static_cast<int>(params[1]));
	if (!o)
	{
		return 0;
	}
	int index = static_cast<int>(params[2]);
	Item::Object::Material *m = findMaterial(*o, index);
	if (!m || !m->text)
	{
		return 0;
	}
	int language = static_cast<int>(params[3]);
	if (!m->text->languageTexts.erase(language))
	{
		return 0;
	}
	Utility::sendObjectMaterialLanguageText(*o, index, language);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetPlayerCameraTargetDynObject(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	Player *p = Utility::findPlayer(static_cast<int>(params[1]));
	if (!p)
	{
		return INVALID_STREAMER_ID;
	}
	int objectid = ompgdk::GetPlayerCameraTargetObject(p->playerId);
	if (objectid != INVALID_OBJECT_ID)
	{
		std::unordered_map<int, int>::iterator r = p->internalObjectsReverse.find(objectid);
		if (r != p->internalObjectsReverse.end())
		{
			return r->second;
		}
	}
	return INVALID_STREAMER_ID;
}
