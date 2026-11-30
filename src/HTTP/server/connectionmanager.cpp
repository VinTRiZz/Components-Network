#include "connectionmanager.hpp"
#include "HTTP/server/connectionsession.hpp"
#include <boost/asio/error.hpp>
#include <boost/system/detail/error_code.hpp>

namespace Network::HTTP {

ConnectionManager::ConnectionManager(
    std::vector<RequestProcessor*>& requestProcessors)
    : m_processors {requestProcessors}
{

}

void ConnectionManager::setLimit(unsigned int limit) &
{
    std::lock_guard<std::mutex> lock(m_connectionMx);
    m_connections.resize(limit);
}

unsigned int ConnectionManager::getLimit() const&
{
    std::lock_guard<std::mutex> lock(m_connectionMx);
    return m_connections.size();
}

void ConnectionManager::setSslContext(asio::ssl::context* ctx)
{
    m_sslContext = ctx;
}

void ConnectionManager::tryAddConnection(asio::ip::tcp::socket&& socket) &
{
    std::lock_guard<std::mutex> lock(m_connectionMx);
    bool isAdded {false};

    // TODO: Replace with signals about connection close
    // TODO: v2 - move checking to layer upper with signals from connections
    for (auto&& con : m_connections) {
        if (!con.isValid()) {
            con = ConnectionSession(m_processors, std::move(socket), m_sslContext);
            isAdded = true;
            break;
        }
    }
    if (!isAdded) [[unlikely]] {
        socket.set_option(boost::asio::socket_base::linger(true, 0));
        socket.close();
    }
}

}  // namespace Network::HTTP
