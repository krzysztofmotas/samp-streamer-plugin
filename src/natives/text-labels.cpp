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

cell AMX_NATIVE_CALL Natives::CreateDynamic3DTextLabel(AMX *amx, cell *params)
{
	CHECK_PARAMS(15);
	if (!Utility::canCreateItem<STREAMER_TYPE_3D_TEXT_LABEL>())
	{
		return INVALID_STREAMER_ID;
	}
	Item::SharedTextLabel textLabel = Utility::newItem<STREAMER_TYPE_3D_TEXT_LABEL>(amx);
	textLabel->text = Utility::convertNativeStringToString(amx, params[1]);
	textLabel->color = static_cast<int>(params[2]);
	textLabel->position = Eigen::Vector3f(amx_ctof(params[3]), amx_ctof(params[4]), amx_ctof(params[5]));
	textLabel->drawDistance = amx_ctof(params[6]);
	Utility::setTextLabelAttachment(textLabel, static_cast<int>(params[7]), static_cast<int>(params[8]));
	textLabel->testLOS = static_cast<int>(params[9]) != 0;
	Utility::setItemFilters(*textLabel, params[10], params[11], params[12], params[14]);
	Utility::setItemStreamDistance(*textLabel, amx_ctof(params[13]));
	textLabel->priority = static_cast<int>(params[15]);
	return Utility::registerItem<STREAMER_TYPE_3D_TEXT_LABEL>(textLabel);
}

cell AMX_NATIVE_CALL Natives::DestroyDynamic3DTextLabel(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::destroyItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::IsValidDynamic3DTextLabel(AMX *amx, cell *params)
{
	CHECK_PARAMS(1);
	return Utility::isValidItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
}

cell AMX_NATIVE_CALL Natives::GetDynamic3DTextLabelText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[1]));
	if (t != core->getData()->textLabels.end())
	{
		cell *text = NULL;
		amx_GetAddr(amx, params[2], &text);
		amx_SetString(text, t->second->text.c_str(), 0, 0, static_cast<size_t>(params[3]));
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::UpdateDynamic3DTextLabelText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[1]));
	if (t != core->getData()->textLabels.end())
	{
		int newColor = static_cast<int>(params[2]);
		std::string newText = Utility::convertNativeStringToString(amx, params[3]);

		if (t->second->color == newColor && t->second->text == newText)
		{
			return 1;
		}

		t->second->color = newColor;
		t->second->text = newText;
		Utility::sendTextLabelText(t->second);
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::UpdateDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[1]));
	if (t != core->getData()->textLabels.end())
	{
		int language = static_cast<int>(params[2]);
		std::string newText = Utility::convertNativeStringToString(amx, params[3]);

		std::unordered_map<int, std::string>::iterator l = t->second->languageTexts.find(language);
		if (l != t->second->languageTexts.end() && l->second == newText)
		{
			return 1;
		}

		t->second->languageTexts[language] = newText;

		Utility::forEachPlayerWithLanguage(&Player::internalTextLabels, t->first, language, [&](Player &player, int internalId)
		{
			ompgdk::UpdatePlayer3DTextLabelText(player.playerId, internalId, t->second->color, newText.c_str());
		});
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::GetDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[1]));
	if (t != core->getData()->textLabels.end())
	{
		int language = static_cast<int>(params[2]);
		cell *text = NULL;
		amx_GetAddr(amx, params[3], &text);
		amx_SetString(text, Utility::getTextLabelTextForLanguage(t->second, language).c_str(), 0, 0, static_cast<size_t>(params[4]));
		return 1;
	}
	return 0;
}

cell AMX_NATIVE_CALL Natives::RemoveDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	std::unordered_map<int, Item::SharedTextLabel>::iterator t = core->getData()->textLabels.find(static_cast<int>(params[1]));
	if (t != core->getData()->textLabels.end())
	{
		int language = static_cast<int>(params[2]);
		std::unordered_map<int, std::string>::iterator l = t->second->languageTexts.find(language);
		if (l == t->second->languageTexts.end())
		{
			return 0;
		}
		t->second->languageTexts.erase(l);

		Utility::forEachPlayerWithLanguage(&Player::internalTextLabels, t->first, language, [&](Player &player, int internalId)
		{
			ompgdk::UpdatePlayer3DTextLabelText(player.playerId, internalId, t->second->color, t->second->text.c_str());
		});
		return 1;
	}
	return 0;
}
