#ifndef STREAMING_ATTACHMENT_CACHE_H
#define STREAMING_ATTACHMENT_CACHE_H

#include <Eigen/Core>

#include <cstdint>
#include <vector>

namespace Streaming
{
	class AttachmentCache
	{
	public:
		void reset();
		bool getPlayerPosition(int playerid, Eigen::Vector3f &position, int &worldid);
		bool getVehiclePosition(int vehicleid, Eigen::Vector3f &position, int &worldid);
		bool isVehicleDriven(int vehicleid);

	private:
		struct Entry
		{
			std::uint32_t stamp = 0;
			bool valid = false;
			Eigen::Vector3f position;
			int worldid = 0;
		};

		Entry *findEntry(std::vector<Entry> &entries, int id);

		std::vector<Entry> players;
		std::vector<Entry> vehicles;
		std::vector<std::uint32_t> drivenVehicles;
		std::uint32_t driversStamp = 0;
		std::uint32_t stamp = 1;
	};
}

#endif
