#pragma once

#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http/status.hpp>
#include <boost/asio/ssl.hpp>

#include <unordered_map>
#include <variant>

#include "datapacket.hpp"

namespace Network::HTTP
{

class RequestProcessor;

namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
using inet = boost::asio::ip::tcp;

/**
 * @brief The ConnectionSession class   Session for connected client
 */
class ConnectionSession
{
public:
    ConnectionSession() = default;
    ConnectionSession(std::vector<RequestProcessor*>& requestProcessors,
                      inet::socket&& socket,
                      asio::ssl::context* ctx = nullptr);

    ConnectionSession(ConnectionSession&& oSess) = default;
    ConnectionSession& operator=(ConnectionSession&& oSess);

    ConnectionSession(const ConnectionSession&) = delete;
    ConnectionSession operator=(const ConnectionSession&) = delete;

    ~ConnectionSession();

    // Common connection info
    void setServerName(const std::string& name) &;
    void setIdentificator(const uint64_t id) &;
    void setTimeout(unsigned timeoutS);

    // I/O processing
    bool sendPacket(DataPacket&& pkt) &;
    bool sendError(http::status status, const std::string& text) &;

    // Headers that will be added every time
    void setStaticHeader(const std::string& name, const std::string& value) &;
    void removeStaticHeader(const std::string& name) &;

    // Lifecycle
    void start() &;
    bool isValid() const &;
    void stop() & noexcept;

private:
    template <typename... Args>
    void logInfo(Args&&... args);

    template <typename... Args>
    void logOk(Args&&... args);

    template <typename... Args>
    void logWarning(Args&&... args);

    template <typename... Args>
    void logError(Args&&... args);

    // Core
    std::vector<RequestProcessor*>* m_pRequestProcessors {};
    std::variant<std::monostate, beast::tcp_stream, asio::ssl::stream<inet::socket> > m_socket;
    asio::ssl::context* m_sslCtx {};
    void handleRequests();

    // Additional
    std::string m_serverName;
    uint64_t m_id {};
    std::unordered_map<std::string, std::string> m_staticHeaders;

    // Connection timeout processing
    alignas(asio::steady_timer) std::array<std::byte, sizeof(asio::steady_timer)> m_timerBuffer;
    asio::steady_timer* m_timer {};
    unsigned m_timerTimeoutS {60};
    void resetTimeout();
};

}
