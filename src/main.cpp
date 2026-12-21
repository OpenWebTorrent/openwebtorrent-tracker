#include <cstdlib>
#include <exception>
#include <iostream>
#include <cxxopts.hpp>

#include "Utils.h"
#include "Version.h"
#include "WebtorrentTracker.h"

int main(int argc, char** argv) {
	cxxopts::Options options("openwebtorrent-tracker", "An open webtorrent tracker");

	options.add_options()
		("p,port", "Port", cxxopts::value<int>()->default_value("8000"))
		("H,host", "Host to listen on (default: all interfaces)", cxxopts::value<std::string>()->default_value(""))
		("k,ssl-key", "SSL key", cxxopts::value<std::string>()->default_value("./localhost-key.pem"))
		("c,ssl-cert", "SSL certificate", cxxopts::value<std::string>()->default_value("./localhost.pem"))
		("no-ssl", "Serve plain websockets (e.g. behind a TLS-terminating proxy)")
		("t,threads", "Worker threads (0 = one per CPU core; default: $OWT_THREADS or 0)", cxxopts::value<unsigned int>()->default_value("0"))
		("idle-timeout", "Seconds without data before a client is pinged, plus up to 16 s for its pong before it is closed (8-960). Keep it below your proxy's idle timeout", cxxopts::value<int>()->default_value("56"))
		("trust-proxy", "Use X-Forwarded-For as client address (only behind a reverse proxy)")
		("max-connections", "Max simultaneous connections (0 = as many as the open file limit allows)", cxxopts::value<size_t>()->default_value("0"))
		("max-connections-per-ip", "Max connections per IPv4 address or IPv6 /64 (0 = unlimited)", cxxopts::value<size_t>()->default_value("0"))
		("rate-limit", "Max messages per second per connection (0 = unlimited)", cxxopts::value<double>()->default_value("50"))
		("rate-burst", "Max messages per connection in a burst", cxxopts::value<double>()->default_value("500"))
		("max-torrents-per-connection", "Max torrents a connection can announce, across all its peer IDs (0 = unlimited)", cxxopts::value<size_t>()->default_value("1000"))
		("allow-full-scrape", "Allow scrape requests without info_hash")
		("offers-between-seeders", "Also give a seeder's offers to other seeders, like bittorrent-tracker (default: only to leechers)")
		("announce-interval", "Announce interval in seconds (peers are dropped after 2 intervals without announcing)", cxxopts::value<int>()->default_value("120"))
		("announce-jitter", "Randomize each reply's interval by up to this percent, so clients don't announce in lockstep (0-50)", cxxopts::value<double>()->default_value("10"))
		("d,debug", "Debug", cxxopts::value<bool>()->default_value("false"))
		("v,version", "Print the version")
		("h,help", "Print usage")
	;

	try {
		auto result = options.parse(argc, argv);

		// Help
		if (result.count("help")) {
			std::cout << options.help() << std::endl;
			return 0;
		}

		// Version
		if (result.count("version")) {
			std::cout << "openwebtorrent-tracker " << owt::VERSION << std::endl;
			return 0;
		}

		// Port
		int port = result["port"].as<int>();
		if (port <= 0 || port > 65535) {
			std::cerr << "Port must be between 1 and 65535" << std::endl;
			return 1;
		}

		int announceInterval = result["announce-interval"].as<int>();
		if (announceInterval <= 0) {
			std::cerr << "Announce interval must be positive" << std::endl;
			return 1;
		}

		double announceJitter = result["announce-jitter"].as<double>();
		if (!(announceJitter >= 0 && announceJitter <= 50)) {
			std::cerr << "Announce jitter must be between 0 and 50 (percent)" << std::endl;
			return 1;
		}

		// Limits enforced by uWebSockets
		int idleTimeout = result["idle-timeout"].as<int>();
		if (idleTimeout < 8 || idleTimeout > 960) {
			std::cerr << "Idle timeout must be between 8 and 960 seconds" << std::endl;
			return 1;
		}

		owt::ServerOptions serverOptions;
		serverOptions.port = port;
		serverOptions.host = result["host"].as<std::string>();
		serverOptions.threads = result["threads"].as<unsigned int>();
		// Environment fallback, so a service file can set threads without breaking
		// older binaries that don't know --threads (they ignore the variable)
		if (!result.count("threads")) {
			if (const char* env = std::getenv("OWT_THREADS"); env != nullptr && *env != '\0') {
				char* end = nullptr;
				unsigned long value = std::strtoul(env, &end, 10);
				if (end == env || *end != '\0' || value > 1024) {
					std::cerr << "OWT_THREADS must be a number between 0 and 1024" << std::endl;
					return 1;
				}
				serverOptions.threads = (unsigned int) value;
			}
		}

		serverOptions.idleTimeout = (unsigned short) idleTimeout;

		// Key & Cert
		if (!result.count("no-ssl")) {
			serverOptions.keyFile = result["ssl-key"].as<std::string>();
			serverOptions.certFile = result["ssl-cert"].as<std::string>();
		}

		// Limits
		serverOptions.trustProxy = result.count("trust-proxy") > 0;
		serverOptions.maxConnections = result["max-connections"].as<size_t>();
		serverOptions.maxConnectionsPerIp = result["max-connections-per-ip"].as<size_t>();
		serverOptions.messageRate = result["rate-limit"].as<double>();
		serverOptions.messageBurst = result["rate-burst"].as<double>();
		serverOptions.tracker.maxSwarmsPerPeer = result["max-torrents-per-connection"].as<size_t>();
		serverOptions.tracker.allowFullScrape = result.count("allow-full-scrape") > 0;
		serverOptions.tracker.offersBetweenSeeders = result.count("offers-between-seeders") > 0;
		serverOptions.tracker.announceInterval = announceInterval;
		serverOptions.tracker.announceIntervalJitter = announceJitter / 100.0;

		bool debug = result["debug"].as<bool>();
		if (debug) {
			owt::Utils::Logger::set_log_level("LOG_DEBUG");
		}

		owt::WebtorrentTracker tracker(serverOptions);
		tracker.run();

		return 0;
	} catch (const std::exception& e) {
		std::cerr << "Error: " << e.what() << std::endl;

		return 1;
	}
}
