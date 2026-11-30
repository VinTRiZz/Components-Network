#pragma once

#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>

#include <mutex>

#include "connectionsession.hpp"

namespace Network::HTTP {

class RequestProcessor;

namespace asio = boost::asio;
using inet = asio::ip::tcp;

/**
 * @brief The ConnectionManager class   Manager to handle connections
 */
class ConnectionManager {
public:
    /**
     * @brief ConnectionManager
     * @param requestProcessors Processors to pass into every connection
     */
    ConnectionManager(std::vector<RequestProcessor*>& requestProcessors);

    /**
     * @brief setLimit  Set limit of connections available
     * @param limit
     */
    void setLimit(unsigned limit) &;
    unsigned getLimit() const &;

    /**
     * @brief setSslContext Set SSL context for all connections
     * @param ctx
     */
    void setSslContext(asio::ssl::context* ctx);

    /**
     * @brief tryAddConnection Add connection if available. Closes socket if not
     * @param socket
     */
    void tryAddConnection(inet::socket&& socket) &;

private:
    std::vector<RequestProcessor*> m_processors;
    std::vector<ConnectionSession> m_connections;
    mutable std::mutex m_connectionMx;
    asio::ssl::context* m_sslContext {};
};

}  // namespace Network::HTTP
