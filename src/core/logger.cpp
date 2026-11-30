#include <stackwell/core/logger.hpp>

#include <filesystem>
#include <memory>

#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>

namespace stackwell
{
    namespace
    {
        constexpr const char* LOGGER_NAME = "Stackwell";
        constexpr std::size_t BYTES_IN_MB = 1024 * 1024;
        constexpr const char* LOG_PATTERN =
            "%Y-%m-%d %H:%M:%S.%e [%^%l%$] [%n] [thread %t] %v";
    }

    void Logger::initialize(const LoggingConfig& config)
    {
        const std::filesystem::path log_path = config.file;

        if (!log_path.parent_path().empty())
        {
            std::filesystem::create_directories(log_path.parent_path());
        }

        // Stackwell is a GUI application: write diagnostics to the rotating
        // log file instead of a stdout console that users cannot see.
        auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
            log_path.string(),
            config.max_size_mb * BYTES_IN_MB,
            config.max_files,
            true
        );

        const auto level = spdlog::level::from_str(config.level);
        file_sink->set_level(level);

        auto logger = std::make_shared<spdlog::logger>(
            LOGGER_NAME,
            file_sink
        );

        logger->set_level(level);
        logger->set_pattern(LOG_PATTERN);
        logger->flush_on(spdlog::level::warn);

        // Reinitialization must not fail because an older logger with the
        // same name is still registered.
        spdlog::drop(LOGGER_NAME);
        spdlog::register_logger(logger);
        spdlog::set_default_logger(logger);

        logger->info("Logging subsystem initialized");
        logger->info("Application: Stackwell");
        logger->info("Log file: {}", log_path.string());
        logger->info("Log level: {}", config.level);
        logger->info(
            "Log rotation: {} MiB per file, {} archived files",
            config.max_size_mb,
            config.max_files
        );
    }

    std::shared_ptr<spdlog::logger> Logger::get()
    {
        return spdlog::get(LOGGER_NAME);
    }

    void Logger::shutdown()
    {
        auto logger = get();

        if (logger)
        {
            logger->info("Logging subsystem stopped");
            logger->flush();
        }

        spdlog::shutdown();
    }
}