#ifndef STREAMING_STREAMED_IDS_H
#define STREAMING_STREAMED_IDS_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Streaming
{
	class StreamedIds
	{
	public:
		inline void set(int id)
		{
			if (id < 0)
			{
				return;
			}
			const std::size_t word = static_cast<std::size_t>(id) / BITS_PER_WORD;
			if (word >= words.size())
			{
				words.resize(word + 1, 0);
			}
			words[word] |= static_cast<std::uint32_t>(1) << (static_cast<std::size_t>(id) % BITS_PER_WORD);
		}

		inline void reset(int id)
		{
			if (id < 0)
			{
				return;
			}
			const std::size_t word = static_cast<std::size_t>(id) / BITS_PER_WORD;
			if (word < words.size())
			{
				words[word] &= ~(static_cast<std::uint32_t>(1) << (static_cast<std::size_t>(id) % BITS_PER_WORD));
			}
		}

		inline bool test(int id) const
		{
			if (id < 0)
			{
				return false;
			}
			const std::size_t word = static_cast<std::size_t>(id) / BITS_PER_WORD;
			return word < words.size() && (words[word] & (static_cast<std::uint32_t>(1) << (static_cast<std::size_t>(id) % BITS_PER_WORD))) != 0;
		}

	private:
		static const std::size_t BITS_PER_WORD = 32;

		std::vector<std::uint32_t> words;
	};
}

#endif
