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
	const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
	if (!t)
	{
		return 0;
	}
	Utility::convertStringToNativeString(amx, params[2], params[3], t->text);
	return 1;
}

cell AMX_NATIVE_CALL Natives::UpdateDynamic3DTextLabelText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
	if (!t)
	{
		return 0;
	}
	int newColor = static_cast<int>(params[2]);
	std::string newText = Utility::convertNativeStringToString(amx, params[3]);

	if (t->color == newColor && t->text == newText)
	{
		return 1;
	}

	t->color = newColor;
	t->text = newText;
	Utility::sendTextLabelText(t);
	return 1;
}

cell AMX_NATIVE_CALL Natives::UpdateDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(3);
	const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
	if (!t)
	{
		return 0;
	}
	int language = static_cast<int>(params[2]);
	std::string newText = Utility::convertNativeStringToString(amx, params[3]);

	std::unordered_map<int, std::string>::iterator l = t->languageTexts.find(language);
	if (l != t->languageTexts.end() && l->second == newText)
	{
		return 1;
	}

	t->languageTexts[language] = newText;
	Utility::sendTextLabelLanguageText(t, language);
	return 1;
}

cell AMX_NATIVE_CALL Natives::GetDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(4);
	const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
	if (!t)
	{
		return 0;
	}
	int language = static_cast<int>(params[2]);
	Utility::convertStringToNativeString(amx, params[3], params[4], Utility::getTextLabelTextForLanguage(t, language));
	return 1;
}

cell AMX_NATIVE_CALL Natives::RemoveDynamic3DTextLabelLangText(AMX *amx, cell *params)
{
	CHECK_PARAMS(2);
	const Item::SharedTextLabel &t = Utility::findItem<STREAMER_TYPE_3D_TEXT_LABEL>(static_cast<int>(params[1]));
	if (!t)
	{
		return 0;
	}
	int language = static_cast<int>(params[2]);
	if (!t->languageTexts.erase(language))
	{
		return 0;
	}
	Utility::sendTextLabelLanguageText(t, language);
	return 1;
}
