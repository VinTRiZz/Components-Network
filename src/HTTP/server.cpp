#include "server.hpp"

#include <Components/Logger/Logger.h>

#include "server/httpcommon.hpp"

#include <boost/asio/error.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio/ssl.hpp>

#include <atomic>
#include <boost/system/detail/error_code.hpp>
#include <thread>
#include <memory>
#include <new>
#include <vector>

#include "server/connectionmanager.hpp"

namespace Network::HTTP
{
namespace asio = boost::asio;
using inet = asio::ip::tcp;

/**
 * @brief The BoostEngine class Engine using Boost.ASIO to work
 */
struct BoostEngine
{
    // just for ease
    std::string& m_serverName;
    asio::io_context& ctx;

    // Core
    inet::socket m_socket;
    inet::acceptor m_acceptor;

    ~BoostEngine() {
        boost::system::error_code ec;
        m_socket.shutdown(inet::socket::shutdown_both, ec);
        if (!ec) {
            COMPLOG_SYNC_ERROR("Failed to shutdown socket:", ec);
        }
        m_acceptor.cancel();
        m_socket.close();
    }
};

/**
 * @brief The Server::Impl class    Implementation
 */
struct Server::Impl
{
    // Core
    std::string m_serverName;
    std::vector<RequestProcessor*> m_processors;
    ConnectionManager m_connectionManager {m_processors};

    // Boost using
    alignas(BoostEngine) std::array<std::byte, sizeof(BoostEngine)> m_boostEngineBuffer;
    BoostEngine* m_boostEngine {};
    void initEngine(asio::io_context& ctx, uint16_t port) & {
        if (m_boostEngine) {
            deinitEngine();
        }
        m_boostEngine = new(m_boostEngineBuffer.data()) BoostEngine {
            .m_serverName {m_serverName},
            .ctx {ctx},
            .m_socket {ctx},
            .m_acceptor {ctx, {asio::ip::make_address(std::string("0.0.0.0")), port}}
        };
    }
    void deinitEngine() & {
        if (!m_boostEngine) {
            return;
        }
        std::destroy_at(m_boostEngine);
        m_boostEngine = nullptr;
    }

    // TLS
    using sslContext_t = asio::ssl::context;
    alignas(sslContext_t) std::array<std::byte, sizeof(sslContext_t)> m_sslContextBuffer;
    sslContext_t* m_ctx {};

    void configureSsl(const SecurityParameters& securePars) & {
        if (m_ctx) {
            std::destroy_at(m_ctx);
            m_ctx = nullptr; // to avoid getting here on SSL configure error
        }
        m_ctx = new(m_sslContextBuffer.data()) asio::ssl::context{asio::ssl::context::tlsv13_server};
        m_ctx->use_certificate_chain_file(securePars.certFile);
        m_ctx->use_private_key_file(securePars.privKeyFile, asio::ssl::context::pem);
    }

    ~Impl() {
        if (m_boostEngine) {
            std::destroy_at(m_boostEngine);
        }
        if (m_ctx) {
            std::destroy_at(m_ctx);
        }
    }
};

Server::Server(const std::string& serverName)
    : d { new(m_implStaticBuffer.data()) Impl{} }
{

}

Server::~Server()
{
    if (!d) { return; }
    auto stopFut = stop();
    if (stopFut.valid()) {
        stopFut.get();
    }
    std::destroy_at(d);
}

std::string_view Server::getName() const&
{
    return d->m_serverName;
}

void Server::setSecurity(const SecurityParameters& securePars) & noexcept(false) {
    d->configureSsl(securePars);
}

void Server::setConnectionLimit(unsigned int maxCount) &
{
    d->m_connectionManager.setLimit(maxCount);
}

unsigned int Server::getConnectionLimit() const&
{
    return d->m_connectionManager.getLimit();
}

void Server::addProcessor(RequestProcessor* pProcessor) &
{
    d->m_processors.push_back(pProcessor);
}

void Server::removeProcessor(RequestProcessor* pProcessor) &
{
    auto targetIt = std::find(d->m_processors.begin(), d->m_processors.end(), pProcessor);
    if (d->m_processors.end() != targetIt) {
        d->m_processors.erase(targetIt);
    }
}

void Server::start(uint16_t port, uint16_t threadCount) &
{
    if (isRunning()) { return; }

    asio::io_context ctx;
    d->initEngine(ctx, port);
    {
        std::vector<std::jthread> threads (threadCount - 1);
        for (uint16_t thNo = 1; thNo < threadCount; ++thNo) {
            threads.emplace_back([&ctx](){
                ctx.run();
            });
        }
        ctx.run();
    }
}

void Server::start(uint16_t port, asio::io_context& ctx) &
{
    if (isRunning()) { return; }

    d->initEngine(ctx, port);
    ctx.run();
}

std::future<void> Server::stop() & {
    if (!isRunning()) { return {}; }
    return std::async([this](){
    });
}

bool Server::isRunning() const & noexcept {
    return ServerStatus::Ready != getStatus();
}

ServerStatus Server::getStatus() const & noexcept {
    return m_status.load(std::memory_order_relaxed);
}

void Server::setStatus(ServerStatus status)
{
    m_status.store(status, std::memory_order_relaxed);
}

void Server::handleConnections()
{
    if (!d->m_boostEngine) [[unlikely]] {
        return;
    }

    // TODO: Check if connection is available and stop accepting for a while

    auto& sock = d->m_boostEngine->m_socket;
    d->m_boostEngine->m_acceptor.async_accept(
        sock, [this, &sock](boost::beast::error_code ec) {
        if (ec) [[unlikely]] {
            COMPLOG_WARNING("Error accepting connection:", ec.message());
            handleConnections();
            return;
        }
        d->m_connectionManager.tryAddConnection(std::move(d->m_boostEngine->m_socket));
        handleConnections();
    });
}

void Server::checkImplCorrectness() {
    constexpr auto SERVER_IMPL_ALIGNMENT {alignof(Server::Impl)};
    static_assert(SERVER_IMPL_ALIGNMENT == IMPL_ALIGNMENT, "Invalid alignment of Server::Impl (requires value update)");

    constexpr auto SERVER_IMPL_SIZE {sizeof(Server::Impl)};
    static_assert(SERVER_IMPL_SIZE == IMPL_SIZE, "Invalid size of Server::Impl (requires value update)");
}

}
