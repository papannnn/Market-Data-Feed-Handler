
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <print>
#include <span>
#include <string>
#include <thread>
#include <vector>

#include <boost/asio/ssl/host_name_verification.hpp>
#include <boost/asio/ssl/stream.hpp>
#include <boost/asio/ssl/stream_base.hpp>
#include <boost/asio/ssl/verify_mode.hpp>

#include <boost/asio/connect.hpp>
#include <boost/asio/io_context.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/asio/ssl/context.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/core/error.hpp>
#include <boost/beast/core/flat_buffer.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/rfc6455.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/beast/websocket/stream.hpp>
#include <boost/beast/websocket/stream_base.hpp>

#include <openssl/tls1.h>


#include "binance/feed_loop.hpp"

#include "concurrency/seqlock.hpp"
#include "logging/log_record.hpp"

#include "orderbook/l2/book_frame.hpp"
#include "orderbook/l2/book_sink.hpp"
#include "orderbook/l2/orderbook.hpp"

class WebSocketUpdates {
public:

    explicit WebSocketUpdates(boost::beast::websocket::stream<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& websocket, boost::beast::flat_buffer& buffer): 
        websocket_{websocket}, buffer_{buffer} {}

    std::optional<std::span<const std::byte>> next() {
        buffer_.consume(buffer_.size());
        boost::beast::error_code ec;
        websocket_.read(buffer_, ec);
        if (ec) {
            return std::nullopt;
        }

        auto data = buffer_.data();
        return std::span{static_cast<const std::byte*>(data.data()), data.size()};
    }

private:
    boost::beast::websocket::stream<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>& websocket_;
    boost::beast::flat_buffer& buffer_;
};

class RestSnapshots {
public:

    explicit RestSnapshots(boost::asio::io_context& io, boost::asio::ssl::context& ctx): io_{io}, ctx_{ctx} {}

    std::vector<std::byte> fetch() {
        boost::asio::ip::tcp::resolver resolver{io_};
        boost::asio::ssl::stream<boost::asio::ip::tcp::socket> rest{io_, ctx_};
        const char* snapshotHost = "api.binance.com";
        auto snapshotResult = resolver.resolve(snapshotHost, "443");
        boost::asio::connect(rest.next_layer(), snapshotResult);
        SSL_ctrl(rest.native_handle(), SSL_CTRL_SET_TLSEXT_HOSTNAME, TLSEXT_NAMETYPE_host_name, const_cast<char*>(snapshotHost));
        rest.set_verify_callback(boost::asio::ssl::host_name_verification(snapshotHost));
        rest.handshake(boost::asio::ssl::stream_base::client);

        boost::beast::http::request<boost::beast::http::empty_body> req{
            boost::beast::http::verb::get, "/api/v3/depth?symbol=BTCUSDT&limit=5000", 11};
        req.set(boost::beast::http::field::host, snapshotHost);
        req.set(boost::beast::http::field::accept, "application/sbe");
        req.set("X-MBX-SBE", "3:6");
        boost::beast::http::write(rest, req);

        boost::beast::flat_buffer restBuffer;
        boost::beast::http::response<boost::beast::http::vector_body<std::byte>> res;
        boost::beast::http::read(rest, restBuffer, res);
        if (res.result_int() != 200) {
            std::cout << "snapshot failed, status " << res.result_int() << '\n';
            return std::vector<std::byte>();
        }

        return std::move(res.body());
    }

private:
    boost::asio::io_context& io_;
    boost::asio::ssl::context& ctx_;
};

class CoutLog {
public:

    void log(const logging::LogRecord& record) {
        switch (record.type) {
            case logging::LogType::GapRecovering:
                std::print("There's a gap, recovering...\n");
                break;
            case logging::LogType::SnapshotLoaded:
                std::print("Snapshot Loaded\n");
                break;
            case logging::LogType::Stopped: {
                auto reason = static_cast<binance::StopReason>(record.value);
                switch (reason) {
                    case binance::StopReason::DecodeError:
                        std::print("Market Data Feed Handler Stopped, reason: Decode Error\n");
                        break;
                    case binance::StopReason::GapAfterRecovery:
                        std::print("Market Data Feed Handler Stopped, reason: Gap After Recovery\n");
                        break;
                    case binance::StopReason::SnapshotFailed:
                        std::print("Market Data Feed Handler Stopped, reason: Snapshot Failed\n");
                        break;
                    case binance::StopReason::StreamEnded:
                        std::print("Market Data Feed Handler Stopped, reason: Stream Ended\n");
                        break;
                }
                break;
            }   
        }
    }
};

template <std::size_t N>
void drawBook(const orderbook::l2::BookFrame<N>& bookFrame) {
    // move the cursor to the top-left corner
    // clear the whole screen
    std::cout << "\x1b[H\x1b[2J";

    bool valid = bookFrame.valid;
    if (!valid) {
        std::cout << "Book not valid" << std::endl;
        return;
    }

    auto bestAsk = bookFrame.asks[0].price;
    auto bestBid = bookFrame.bids[0].price;
    double spread = (static_cast<double>(bestAsk) / 1e8) - (static_cast<double>(bestBid) / 1e8);

    std::cout << "    PRICE    QTY" << std::endl;
    for (std::size_t i = bookFrame.askCnt; i-- > 0;) {
        std::cout << "ASK " << std::fixed << std::setprecision(2) << static_cast<double>(bookFrame.asks[i].price) / 1e8 << " " << std::setprecision(5) << static_cast<double>(bookFrame.asks[i].qty) / 1e8 << std::endl;
    }

    std::cout << std::fixed << std::setprecision(2) << "  ---spread " << spread << "---" << std::endl;

    for (std::size_t i = 0; i < bookFrame.bidCnt; ++i) {
        std::cout << "BID " << std::fixed << std::setprecision(2) << static_cast<double>(bookFrame.bids[i].price) / 1e8 << " " << std::setprecision(5) << static_cast<double>(bookFrame.bids[i].qty) / 1e8 << std::endl;
    }
}

int main() {

    boost::beast::net::io_context io;
    boost::asio::ip::tcp::resolver resolver{io};

    const char* host = "stream-sbe.binance.com";
    auto results = resolver.resolve(host, "9443");
    for (const auto& entry : results) {
        std::cout << entry.endpoint() << '\n';   // prints IP:port
    }
    
    boost::asio::ssl::context ctx{boost::asio::ssl::context::tls_client};
    ctx.set_default_verify_paths();
    ctx.set_verify_mode(boost::asio::ssl::verify_peer);

    boost::beast::websocket::stream<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> ws{io, ctx};
    auto& tls = ws.next_layer();
    tls.next_layer().open(boost::asio::ip::tcp::v4());
    tls.next_layer().set_option(boost::asio::socket_base::receive_buffer_size(4 * 1024 * 1024));
    
    auto endpoint = boost::beast::net::connect(tls.next_layer(), results);
    std::cout << "connected to " << endpoint << '\n';

    SSL_ctrl(tls.native_handle(), SSL_CTRL_SET_TLSEXT_HOSTNAME, TLSEXT_NAMETYPE_host_name, const_cast<char*>(host));
    tls.set_verify_callback(boost::asio::ssl::host_name_verification(host));
    tls.handshake(boost::asio::ssl::stream_base::client);
    std::cout << "TLS ok\n";

    const char* apiKey = std::getenv("BINANCE_API_KEY");
    if (apiKey == nullptr) {
        std::cout << "BINANCE_API_KEY not being set\n";
        return 1;
    }

    ws.set_option(boost::beast::websocket::stream_base::decorator(
        [apiKey] (boost::beast::websocket::request_type& req) {
            req.set("X-MBX-APIKEY", apiKey);
        }
    ));

    ws.handshake(host, "/ws/btcusdt@depth");
    std::cout << "Websocket ok\n";

    boost::beast::flat_buffer buffer;
    buffer.reserve(64 * 1024);

    orderbook::l2::Orderbook<std::size_t{1} << 27> orderbook(0, 1'000'000);
    orderbook::l2::BookSink<std::size_t{1} << 27> sink(orderbook);

    WebSocketUpdates websocketUpdates(ws, buffer);
    RestSnapshots restSnapshots(io, ctx);
    CoutLog coutLog;

    binance::FeedLoop<WebSocketUpdates, RestSnapshots, orderbook::l2::BookSink<std::size_t{1} << 27>, CoutLog> feedLoop(
        websocketUpdates, restSnapshots, sink, coutLog);

    concurrency::Seqlock<orderbook::l2::BookFrame<10>> latestBookFrame;

    std::jthread display([&latestBookFrame](std::stop_token stopToken) {
        while (!stopToken.stop_requested()) {
            drawBook(latestBookFrame.read());
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    });

    auto startResult = feedLoop.start();
    if (!startResult.has_value()) {
        return 1;
    }

    while (true) {
        auto stepResult = feedLoop.step();
        if (!stepResult.has_value()) {
            return 1;
        }

        latestBookFrame.write(orderbook::l2::makeFrame<10>(orderbook));
    }

    return 0;
}
