#pragma once

#include "httpcommon.hpp"

#include <vector>

namespace Network::HTTP {

/**
 * @brief The DataPacket class    Simple string data packet
 */
struct DataPacket
{
    // Common fields
    Method      method;
    std::string target;
    uint8_t     httpVersion;    // 101 --> HTTP/1.1

    // Configuration headers
    std::string host;                   // Host
    std::string agent;                  // User-Agent
    std::vector<BodyType> acceptedTypes;// Accept
    std::string auth;                   // Authorization

    // Body
    BodyType    bodyType;   // Content-Type
    std::string body;       // Content-Length, Body

    // Response data
    uint16_t    status;     // To be inserted in response
};

}  // namespace Network::HTTP
