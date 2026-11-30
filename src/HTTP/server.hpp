#pragma once

#include <atomic>
#include <string>
#include <vector>
#include <array>
#include <future>
#include <stdint.h>

#include <Components/ExtraClasses/Error.h>

// Boost classes
namespace boost::asio {
class io_context;

namespace ssl {
class context;
}
}

namespace Network::HTTP
{

class RequestProcessor;
class SecurityParameters;

/**
 * @brief The ServerStatus enum Status of a server
 */
enum ServerStatus : uint8_t
{
    Invalid,    // Error occured during init, deinit, start etc.
    Ready,      // Can be started
    Busy,       // Initing or deiniting, stopping, etc.
    Running,    // Started
};

/**
 * @brief The Server class  Simple server endpoint, based on Boost.ASIO and Boost.Beast
 */
class Server : public ExtraClasses::ErrorUserBase<ExtraClasses::ErrorObject>
{
public:
    Server(const std::string& serverName);
    ~Server();

    std::string_view getName() const &;

    // TLS setup
    void setSecurity(const SecurityParameters &securePars) & noexcept(false);

    /**
     * @brief setConnectionLimit    Set limit of connections per server
     * @param maxCount
     */
    void setConnectionLimit(unsigned maxCount) &;
    unsigned getConnectionLimit() const &;

    // Processors for targets
    void addProcessor(RequestProcessor* pProcessor) &;
    void removeProcessor(RequestProcessor* pProcessor) &;

    /**
     * @brief start         Starts server, blocking calling thread
     * @param port          Port to listen for
     * @param threadCount   Thread count for a server
     */
    void start(uint16_t port, uint16_t threadCount = 1) &;

    /**
     * @brief start Starts server, blocking calling thread and starting context
     * @param port  Port to listen for
     * @param ctx   Context to use for a server
     */
    void start(uint16_t port, boost::asio::io_context& ctx) &;

    /**
     * @brief stop  Try stop server asynchronously
     * @return      Invalid future if server is already stopped
     */
    std::future<void> stop() &;

    // Status checking
    bool isRunning() const & noexcept;
    ServerStatus getStatus() const & noexcept;

private:
    std::atomic<ServerStatus> m_status {ServerStatus::Ready};
    void setStatus(ServerStatus status);

    void handleConnections();

    // For stack pimpl
    constexpr static inline auto IMPL_SIZE {384};
    constexpr static inline auto IMPL_ALIGNMENT {8};
    alignas(IMPL_ALIGNMENT) std::array<std::byte, IMPL_SIZE> m_implStaticBuffer;
    static void checkImplCorrectness(); // for checking purposes
    struct Impl;
    Impl* d {};
};

}
