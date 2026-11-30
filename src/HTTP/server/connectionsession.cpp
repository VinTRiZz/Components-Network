#include "connectionsession.hpp"

#include <Components/Logger/Logger.h>

#include <boost/beast/core/tcp_stream.hpp>
#include <boost/exception/diagnostic_information.hpp>
#include <boost/exception/exception.hpp>
#include <chrono>
#include <variant>

namespace Network::HTTP {

template<typename... Args>
void ConnectionSession::logInfo(Args&&... args) {
    COMPLOG_INFO("HTTP::Connection", m_id, ":", std::forward<Args>(args)...);
}

template<typename... Args>
void ConnectionSession::logOk(Args&&... args) {
    COMPLOG_OK("HTTP::Connection", m_id, ":", std::forward<Args>(args)...);
}

template<typename... Args>
void ConnectionSession::logWarning(Args&&... args) {
    COMPLOG_WARNING("HTTP::Connection", m_id, ":", std::forward<Args>(args)...);
}

template<typename... Args>
void ConnectionSession::logError(Args&&... args) {
    COMPLOG_ERROR("HTTP::Connection", m_id, ":", std::forward<Args>(args)...);
}

ConnectionSession::ConnectionSession(
    std::vector<RequestProcessor*>& requestProcessors, inet::socket&& socket,
    asio::ssl::context* ctx)
    : m_pRequestProcessors {&requestProcessors}
{
    m_timer = new (m_timerBuffer.data()) asio::steady_timer{socket.get_executor()};

    if (ctx) {
        m_socket.emplace<asio::ssl::stream<inet::socket> >(std::move(socket), *ctx);
    } else {
        m_socket.emplace<beast::tcp_stream>(std::move(socket));
    }
}

ConnectionSession& ConnectionSession::operator=(ConnectionSession&& oSess) {
    if (&oSess == this) { return *this; }
    // TODO: write-up
    return *this;
}

ConnectionSession::~ConnectionSession() {
    stop();
}

void ConnectionSession::setServerName(const std::string& name) & {
    m_serverName = name;
}

void ConnectionSession::setIdentificator(const uint64_t id) & {
    m_id = id;
}

void ConnectionSession::setTimeout(unsigned int timeoutS) {
    m_timerTimeoutS = timeoutS;
    resetTimeout();
}

bool ConnectionSession::sendPacket(DataPacket&& pkt) & {
    if (!isValid()) [[unlikely]] {
        return false;
    }
    // TODO: Send data
    return false;
}

bool ConnectionSession::sendError(http::status status,
                                  const std::string& text) & {
    if (!isValid()) [[unlikely]] {
        return false;
    }
    // TODO: Create and send data
    return false;
}

void ConnectionSession::setStaticHeader(const std::string& name,
                                        const std::string& value) & {
    m_staticHeaders[name] = value;
}

void ConnectionSession::removeStaticHeader(const std::string& name) & {
    m_staticHeaders.erase(name);
}

void ConnectionSession::start() & {
    // TODO: Start handling connections
}

bool ConnectionSession::isValid() const& {
    return !std::holds_alternative<std::monostate>(
        m_socket);  // TODO: Add checks
}

void ConnectionSession::stop() & noexcept {
    if (!isValid()) {
        return;
    }

    // Assume timer exist here
    assert(nullptr != m_timer);
    logInfo("Closing");

    beast::error_code ec;
    try {
        // Remove timer
        m_timer->cancel();
        std::destroy_at(m_timer);

        // Try to shutdown
        if (std::holds_alternative<beast::tcp_stream>(m_socket)) {
            std::get<beast::tcp_stream>(m_socket).socket().shutdown(
                inet::socket::shutdown_both, ec);
            if (ec && ec != boost::asio::error::not_connected) {
                logError("Disconnect:", ec.message());
                return;
            }
            std::get<beast::tcp_stream>(m_socket).close();
        } else if (std::holds_alternative<asio::ssl::stream<inet::socket>>(
                       m_socket)) {
            std::get<asio::ssl::stream<inet::socket>>(m_socket).shutdown(ec);
            if (ec == asio::error::eof ||
                ec == asio::ssl::error::stream_truncated ||
                ec == boost::asio::error::operation_aborted) {
                ec = {};
            }
            if (ec && ec != boost::asio::error::not_connected) {
                logError("SSL shutdown:", ec.message());
                return;
            }

            std::get<asio::ssl::stream<inet::socket>>(m_socket)
                .lowest_layer()
                .shutdown(inet::socket::shutdown_both, ec);
            if (ec && ec != boost::asio::error::not_connected) {
                logError("SSL Disconnect:", ec.message());
                return;
            }
            std::get<asio::ssl::stream<inet::socket>>(m_socket)
                .lowest_layer()
                .close();
        } else {
            logError("Invalid state of a socket to deinit");  // Must not get
                                                              // here, but...
        }
    } catch (const boost::exception& ex) {
        logError("ASIO exception:", boost::diagnostic_information(ex));
    } catch (const std::exception& ex) {
        logError("STD exception:", ex.what());
    } catch (...) {
        logError("Unknown exception in destructor!");
    }

    logOk("Closed");
}

void ConnectionSession::handleRequests() {
    if (std::holds_alternative<asio::ssl::stream<inet::socket>>(m_socket)) {
        boost::system::error_code ec;
        std::get<asio::ssl::stream<inet::socket>>(m_socket).handshake(
            asio::ssl::stream_base::server, ec);
        if (ec && (ec != asio::ssl::error::stream_truncated)) {
            logError("SSL handshake error, closing connection. Reason:",
                          ec.message());
            std::get<asio::ssl::stream<inet::socket>>(m_socket)
                .lowest_layer()
                .shutdown(asio::socket_base::shutdown_both);
            return;
        }
    }

    auto readHandler = [this](
                           beast::error_code ec,
                           std::size_t bytes_transferred) {
        if ((ec == beast::errc::not_connected) | (ec == asio::error::eof) |
            (ec == asio::error::connection_reset) |
            (ec == asio::ssl::error::stream_truncated) |
            (ec == asio::error::operation_aborted)) {
            return;
        }

        if (ec) {
            logError("Read error:", ec.message());
            stop();
            return;
        }

        DataPacket request;
        // request.target = m_request.target();
        // request.body = std::move(beast::buffers_to_string(m_request.body().data()));

        // if (m_request.count(http::field::content_type)) {
        //     auto bodyType = to_string(m_request.at(http::field::content_type));
        //     request.bodyType = request.fromString(bodyType);
        // }

        // logInfo("Request:", m_request.method_string(),
        //              request.target, "(", request.toString(request.bodyType),
        //              ")");

        // MethodType targetMethodType;
        // switch (m_request.method()) {
        //     case http::verb::get:
        //         targetMethodType = MethodType::Get;
        //         break;
        //     case http::verb::put:
        //         targetMethodType = MethodType::Put;
        //         break;
        //     case http::verb::post:
        //         targetMethodType = MethodType::Post;
        //         break;
        //     case http::verb::delete_:
        //         targetMethodType = MethodType::Delete;
        //         break;

        //     default:  // От варнингов
        //         break;
        // }

        // if (auto targetProcessor = m_processors.find(targetMethodType);
        //     targetProcessor != m_processors.end()) {
        //     targetProcessor->second(std::move(request));
        // } else {
        //     logInfo("Unknown method:", m_request.method_string());
        //     sendErrorResponse(http::status::method_not_allowed,
        //                       "Invalid method");
        // }

        handleRequests();
    };

    std::visit(
        [=](auto& sock) {
            // http::async_read(sock, m_buffer, m_request, readHandler);
        },
        m_socket);
    resetTimeout();
}

void ConnectionSession::resetTimeout() {
    m_timer->cancel();
    m_timer->expires_after(std::chrono::seconds(m_timerTimeoutS));
    m_timer->async_wait([this](beast::error_code ec) {
        if (ec) {
            return;
        }  // Errors are ignored
        logError("Timeout");
        stop();
    });
}

}  // namespace Network::HTTP
