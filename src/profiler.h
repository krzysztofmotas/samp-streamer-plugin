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

#ifndef PROFILER_H
#define PROFILER_H

#include <chrono>
#include <string>
#include <vector>

namespace Profiler
{
	enum Section
	{
		SECTION_AUTOMATIC_UPDATE,
		SECTION_UNRELIABLE_UPDATES,
		SECTION_ACTIVE_ITEMS,
		SECTION_MOVING_OBJECTS,
		SECTION_ATTACHED_AREAS,
		SECTION_ATTACHED_OBJECTS,
		SECTION_ATTACHED_TEXT_LABELS,
		SECTION_PLAYER_UPDATE,
		SECTION_MANUAL_UPDATE,
		SECTION_AREAS,
		SECTION_CHECKPOINTS,
		SECTION_RACE_CHECKPOINTS,
		SECTION_MAP_ICONS,
		SECTION_OBJECTS,
		SECTION_PICKUPS,
		SECTION_TEXT_LABELS,
		SECTION_DISCOVER_ACTORS,
		SECTION_STREAM_ACTORS,
		SECTION_CHUNK_UPDATE,
		SECTION_CHUNK_DISCOVER_OBJECTS,
		SECTION_CHUNK_STREAM_OBJECTS,
		SECTION_CHUNK_DISCOVER_MAP_ICONS,
		SECTION_CHUNK_STREAM_MAP_ICONS,
		SECTION_CHUNK_DISCOVER_TEXT_LABELS,
		SECTION_CHUNK_STREAM_TEXT_LABELS,
		SECTION_CALLBACKS,
		SECTION_COUNT
	};

	extern bool enabled;

	void setEnabled(bool value);
	void reset();
	void record(Section section, std::chrono::steady_clock::duration elapsed);
	std::vector<std::string> buildReport();

	class Scope
	{
	public:
		explicit Scope(Section section) : section(section), active(enabled)
		{
			if (active)
			{
				start = std::chrono::steady_clock::now();
			}
		}

		~Scope()
		{
			if (active)
			{
				record(section, std::chrono::steady_clock::now() - start);
			}
		}

		Scope(const Scope &) = delete;
		Scope &operator=(const Scope &) = delete;
	private:
		Section section;
		bool active;
		std::chrono::steady_clock::time_point start;
	};
}

#endif
