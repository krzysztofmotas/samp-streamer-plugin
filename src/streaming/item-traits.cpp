#include "../main.h"

#include "item-traits.h"

void Streaming::MapIconTraits::destroy(Player &player, std::unordered_map<int, int>::iterator internalItem)
{
	ompgdk::RemovePlayerMapIcon(player.playerId, internalItem->second);
	core->getNetworkPacer()->consume(player, StreamCost::REMOVE_MAP_ICON_BYTES, StreamCost::MAP_ICON_WORK);
	player.mapIconIdentifier.remove(internalItem->second, player.internalMapIcons.size());
	player.internalMapIcons.erase(internalItem);
}

bool Streaming::MapIconTraits::create(Player &player, const SharedItem &sharedItem, StreamState &)
{
	const ItemType &item = *sharedItem;
	const int internalId = player.mapIconIdentifier.get();
	ompgdk::SetPlayerMapIcon(player.playerId, internalId, item.position[0], item.position[1], item.position[2], item.type, item.color, item.style);
	core->getNetworkPacer()->consume(player, StreamCost::SET_MAP_ICON_BYTES, StreamCost::MAP_ICON_WORK);
	player.internalMapIcons.insert(std::make_pair(item.mapIconId, internalId));
	return true;
}

Streaming::StreamDecision Streaming::ObjectTraits::prepare(const Player &player, const ItemType &item, bool automatic, StreamState &state)
{
	state.internalBaseId = INVALID_STREAMER_ID;
	if (item.attach && item.attach->object != INVALID_STREAMER_ID)
	{
		std::unordered_map<int, int>::const_iterator base = player.internalObjects.find(item.attach->object);
		if (base == player.internalObjects.end())
		{
			return STREAM_DROP;
		}
		state.internalBaseId = base->second;
	}
	state.slotCount = item.materials.size();
	if (automatic && state.materialCount > 0 && state.materialCount + state.slotCount > state.materialChunkSize)
	{
		return STREAM_STOP;
	}
	return STREAM_PROCEED;
}

void Streaming::ObjectTraits::destroy(Player &player, std::unordered_map<int, int>::iterator internalItem)
{
	ompgdk::DestroyPlayerObject(player.playerId, internalItem->second);
	core->getNetworkPacer()->consume(player, StreamCost::SMALL_OBJECT_RPC_BYTES, StreamCost::DESTROY_WORK);
	player.eraseInternalObject(internalItem);
}

bool Streaming::ObjectTraits::create(Player &player, const SharedItem &sharedItem, StreamState &state)
{
	const ItemType &item = *sharedItem;
	NetworkPacer *pacer = core->getNetworkPacer();
	const bool inlineMaterials = state.slotCount && core->getMaterialInliner()->getEnabled();
	if (inlineMaterials)
	{
		core->getMaterialInliner()->begin(player.playerId);
	}
	const int internalId = ompgdk::CreatePlayerObject(player.playerId, item.modelId, item.position[0], item.position[1], item.position[2], item.rotation[0], item.rotation[1], item.rotation[2], item.drawDistance);
	if (internalId == INVALID_OBJECT_ID)
	{
		if (inlineMaterials)
		{
			core->getMaterialInliner()->finish();
		}
		return false;
	}
	int bytes = StreamCost::CREATE_OBJECT_BYTES;
	float work = StreamCost::CREATE_WORK;
	int messages = 1;
	for (std::unordered_map<int, Item::Object::Material>::const_iterator m = item.materials.begin(); m != item.materials.end(); ++m)
	{
		if (m->second.main)
		{
			ompgdk::SetPlayerObjectMaterial(player.playerId, internalId, m->first, m->second.main->modelId, m->second.main->txdFileName.c_str(), m->second.main->textureName.c_str(), m->second.main->materialColor);
			bytes += StreamCost::MATERIAL_BYTES + static_cast<int>(m->second.main->txdFileName.length() + m->second.main->textureName.length());
			work += StreamCost::MATERIAL_WORK;
			++messages;
		}
		else if (m->second.text)
		{
			const std::string &text = Utility::getMaterialTextForLanguage(m->second.text, player.language);
			ompgdk::SetPlayerObjectMaterialText(player.playerId, internalId, text.c_str(), m->first, m->second.text->materialSize, m->second.text->fontFace.c_str(), m->second.text->fontSize, m->second.text->bold, m->second.text->fontColor, m->second.text->backColor, m->second.text->textAlignment);
			bytes += StreamCost::MATERIAL_TEXT_BYTES + static_cast<int>(m->second.text->fontFace.length() + text.length());
			work += StreamCost::MATERIAL_TEXT_WORK;
			++messages;
		}
	}
	// The inlined CreateObject only goes out here, so attach and move RPCs must come after
	if (inlineMaterials)
	{
		ObjectMaterialInliner::SentRpcs sent = core->getMaterialInliner()->finish();
		bytes = sent.bytes;
		messages = sent.messages;
	}
	pacer->consume(player, bytes, work, messages);
	if (item.attach)
	{
		if (state.internalBaseId != INVALID_STREAMER_ID)
		{
			ompgdk::AttachPlayerObjectToObject(player.playerId, internalId, state.internalBaseId, item.attach->positionOffset[0], item.attach->positionOffset[1], item.attach->positionOffset[2], item.attach->rotation[0], item.attach->rotation[1], item.attach->rotation[2], item.attach->syncRotation);
			pacer->consume(player, StreamCost::ATTACH_OBJECT_BYTES, 0.0f);
		}
		else if (item.attach->player != INVALID_PLAYER_ID)
		{
			ompgdk::AttachPlayerObjectToPlayer(player.playerId, internalId, item.attach->player, item.attach->positionOffset[0], item.attach->positionOffset[1], item.attach->positionOffset[2], item.attach->rotation[0], item.attach->rotation[1], item.attach->rotation[2]);
			pacer->consume(player, StreamCost::ATTACH_OBJECT_BYTES, 0.0f);
		}
		else if (item.attach->vehicle != INVALID_VEHICLE_ID)
		{
			ompgdk::AttachPlayerObjectToVehicle(player.playerId, internalId, item.attach->vehicle, item.attach->positionOffset[0], item.attach->positionOffset[1], item.attach->positionOffset[2], item.attach->rotation[0], item.attach->rotation[1], item.attach->rotation[2]);
			pacer->consume(player, StreamCost::ATTACH_OBJECT_BYTES, 0.0f);
		}
	}
	else if (item.move)
	{
		ompgdk::MovePlayerObject(player.playerId, internalId, std::get<0>(item.move->position)[0], std::get<0>(item.move->position)[1], std::get<0>(item.move->position)[2], item.move->speed, std::get<0>(item.move->rotation)[0], std::get<0>(item.move->rotation)[1], std::get<0>(item.move->rotation)[2]);
		pacer->consume(player, StreamCost::MOVE_OBJECT_BYTES, 0.0f);
	}
	state.materialCount += state.slotCount;
	if (item.noCameraCollision)
	{
		ompgdk::SetPlayerObjectNoCameraCol(player.playerId, internalId);
		pacer->consume(player, StreamCost::SMALL_OBJECT_RPC_BYTES, 0.0f);
	}
	player.insertInternalObject(item.objectId, internalId);
	return true;
}

void Streaming::TextLabelTraits::destroy(Player &player, std::unordered_map<int, int>::iterator internalItem)
{
	ompgdk::DeletePlayer3DTextLabel(player.playerId, internalItem->second);
	core->getNetworkPacer()->consume(player, StreamCost::DELETE_TEXT_LABEL_BYTES, StreamCost::DESTROY_WORK);
	player.internalTextLabels.erase(internalItem);
}

bool Streaming::TextLabelTraits::create(Player &player, const SharedItem &sharedItem, StreamState &)
{
	const ItemType &item = *sharedItem;
	const std::string &text = Utility::getTextLabelTextForLanguage(sharedItem, player.language);
	const int internalId = ompgdk::CreatePlayer3DTextLabel(player.playerId, text.c_str(), item.color, item.position[0], item.position[1], item.position[2], item.drawDistance, item.attach ? item.attach->player : INVALID_PLAYER_ID, item.attach ? item.attach->vehicle : INVALID_VEHICLE_ID, item.testLOS);
	if (internalId == INVALID_TEXT_LABEL_ID)
	{
		return false;
	}
	core->getNetworkPacer()->consume(player, StreamCost::CREATE_TEXT_LABEL_BYTES + static_cast<int>(text.length()), StreamCost::CREATE_WORK);
	player.internalTextLabels.insert(std::make_pair(item.textLabelId, internalId));
	return true;
}

void Streaming::ObjectTraits::onRemovedFromGrid(const SharedItem &item)
{
	if (item->attach)
	{
		core->getStreamer()->attachedObjects.erase(item);
	}
	if (item->move)
	{
		core->getStreamer()->movingObjects.erase(item);
	}
}

void Streaming::PickupTraits::destroy(Player &player, std::unordered_map<int, int>::iterator internalItem)
{
	ompgdk::DestroyPlayerPickup(player.playerId, internalItem->second);
	player.eraseInternalPickup(internalItem);
}

bool Streaming::PickupTraits::create(Player &player, const SharedItem &sharedItem, StreamState &)
{
	const ItemType &item = *sharedItem;
	const int internalId = ompgdk::CreatePlayerPickup(player.playerId, item.modelId, item.type, item.position[0], item.position[1], item.position[2], -1);
	if (internalId == INVALID_PICKUP_ID)
	{
		return false;
	}
	player.insertInternalPickup(item.pickupId, internalId);
	return true;
}

void Streaming::TextLabelTraits::onRemovedFromGrid(const SharedItem &item)
{
	if (item->attach)
	{
		core->getStreamer()->attachedTextLabels.erase(item);
	}
}
