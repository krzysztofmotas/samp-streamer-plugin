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
#include "profiler.h"
#include "core.h"

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>

namespace Profiler
{
	bool enabled = false;

	namespace
	{
		struct Statistics
		{
			std::uint64_t calls = 0;
			std::int64_t totalNanoseconds = 0;
			std::int64_t maxNanoseconds = 0;
		};

		const char *sectionNames[SECTION_COUNT] =
		{
			"automatic update (tick)",
			"  unreliable updates",
			"  active items",
			"    moving objects",
			"    attached areas",
			"    attached objects",
			"    attached text labels",
			"  player update",
			"manual update (Streamer_Update)",
			"    areas",
			"    checkpoints",
			"    race checkpoints",
			"    map icons",
			"    objects",
			"    pickups",
			"    text labels",
			"    discover actors",
			"  stream actors",
			"  chunk update",
			"    discover objects",
			"    stream objects",
			"    discover map icons",
			"    stream map icons",
			"    discover text labels",
			"    stream text labels",
			"  callbacks (Pawn)"
		};

		const std::int64_t kSlowTickNanoseconds = 1000000;
		const std::int64_t kVerySlowTickNanoseconds = 5000000;

		Statistics statistics[SECTION_COUNT];
		std::uint64_t slowTicks = 0;
		std::uint64_t verySlowTicks = 0;
		std::chrono::steady_clock::time_point windowStart;
		std::chrono::steady_clock::time_point windowEnd;

		std::string formatLine(const char *format, ...)
		{
			char buffer[256];
			va_list args;
			va_start(args, format);
			std::vsnprintf(buffer, sizeof(buffer), format, args);
			va_end(args);
			return buffer;
		}
	}

	void setEnabled(bool value)
	{
		if (value == enabled)
		{
			return;
		}
		if (value)
		{
			reset();
		}
		else
		{
			windowEnd = std::chrono::steady_clock::now();
		}
		enabled = value;
	}

	void reset()
	{
		std::fill(std::begin(statistics), std::end(statistics), Statistics());
		slowTicks = 0;
		verySlowTicks = 0;
		windowStart = windowEnd = std::chrono::steady_clock::now();
	}

	void record(Section section, std::chrono::steady_clock::duration elapsed)
	{
		const std::int64_t nanoseconds = std::chrono::duration_cast<std::chrono::nanoseconds>(elapsed).count();
		Statistics &entry = statistics[section];
		++entry.calls;
		entry.totalNanoseconds += nanoseconds;
		entry.maxNanoseconds = std::max(entry.maxNanoseconds, nanoseconds);
		if (section == SECTION_AUTOMATIC_UPDATE)
		{
			if (nanoseconds > kSlowTickNanoseconds)
			{
				++slowTicks;
			}
			if (nanoseconds > kVerySlowTickNanoseconds)
			{
				++verySlowTicks;
			}
		}
	}

	std::vector<std::string> buildReport()
	{
		std::vector<std::string> lines;
		const std::chrono::steady_clock::time_point end = enabled ? std::chrono::steady_clock::now() : windowEnd;
		const double windowSeconds = std::chrono::duration<double>(end - windowStart).count();
		const double windowNanoseconds = std::max(windowSeconds * 1e9, 1.0);
		Data *data = core->getData();
		Streamer *streamer = core->getStreamer();

		lines.push_back(formatLine("Streamer profile: %.1f s, %s, %llu ticks (%llu over 1 ms, %llu over 5 ms)", windowSeconds, enabled ? "running" : "stopped", static_cast<unsigned long long>(statistics[SECTION_AUTOMATIC_UPDATE].calls), static_cast<unsigned long long>(slowTicks), static_cast<unsigned long long>(verySlowTicks)));
		lines.push_back(formatLine("Items: %u players, %u objects (%u attached, %u moving), %u text labels (%u attached), %u areas (%u attached), %u pickups, %u map icons, %u checkpoints, %u race checkpoints, %u actors",
			static_cast<unsigned>(data->players.size()),
			static_cast<unsigned>(data->objects.size()), static_cast<unsigned>(streamer->attachedObjects.size()), static_cast<unsigned>(streamer->movingObjects.size()),
			static_cast<unsigned>(data->textLabels.size()), static_cast<unsigned>(streamer->attachedTextLabels.size()),
			static_cast<unsigned>(data->areas.size()), static_cast<unsigned>(streamer->attachedAreas.size()),
			static_cast<unsigned>(data->pickups.size()), static_cast<unsigned>(data->mapIcons.size()),
			static_cast<unsigned>(data->checkpoints.size()), static_cast<unsigned>(data->raceCheckpoints.size()),
			static_cast<unsigned>(data->actors.size())));
		lines.push_back(formatLine("%-34s %10s %11s %7s %10s %10s", "section", "calls", "total ms", "share", "avg us", "max us"));
		for (int i = 0; i < SECTION_COUNT; ++i)
		{
			const Statistics &entry = statistics[i];
			if (!entry.calls)
			{
				continue;
			}
			lines.push_back(formatLine("%-34s %10llu %11.1f %6.2f%% %10.2f %10.1f",
				sectionNames[i],
				static_cast<unsigned long long>(entry.calls),
				entry.totalNanoseconds / 1e6,
				entry.totalNanoseconds * 100.0 / windowNanoseconds,
				entry.totalNanoseconds / 1e3 / entry.calls,
				entry.maxNanoseconds / 1e3));
		}
		return lines;
	}
}
