#pragma once

#include <string>
#include <optional>

#include "datapacket.hpp"

namespace Network::HTTP {

/**
 * @brief The RequestProcessor class    Processor to configure and set up into server
 */
class RequestProcessor {
public:
    virtual ~RequestProcessor() = default;

    virtual bool canProcess(const DataPacket& pkt) const = 0;
    virtual std::optional<DataPacket> process(DataPacket&& request) = 0;
};

}  // namespace Network::HTTP
