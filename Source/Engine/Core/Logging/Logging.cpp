#include "AmethystPCH.h"
#include "Logging.h"
#include "Core/Misc/Paths.h"

#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

void CLogging::Initialize()
{
    if (bIsInitialized)
    {
        m_EngineLogger->warn("Logging has already been initialized! It cannot be initialized more than once!");
        return;
    }

    const std::filesystem::path LogsDirectory = GetLogsDirectory();

    if (!std::filesystem::exists(LogsDirectory))
        std::filesystem::create_directories(LogsDirectory);

    const std::filesystem::path LogFileName = LogsDirectory / "FridayNightFunkin-latest.log";

    // If the "latest" log file exists, we rename it. This allows for the backup of older log files.
    if (std::filesystem::exists(LogFileName))
    {
        const std::string BackupName = std::format("FridayNightFunkin-{}.log", GetTimestampString());
        const std::filesystem::path BackupPath = LogsDirectory / BackupName;

        std::filesystem::rename(LogFileName, BackupPath);
    }

    std::vector<spdlog::sink_ptr> LoggerSinks =
    {
        std::make_shared<spdlog::sinks::basic_file_sink_mt>(LogFileName.string(), true),

        // The console is disabled in Distribution builds, so we only create a console logger if we aren't building in Distribution.
        #ifndef AMETHYST_BUILD_DISTRIBUTION
            std::make_shared<spdlog::sinks::stdout_color_sink_mt>()
        #endif
    };

    LoggerSinks[0]->set_pattern("[%I:%M:%S.%e] [%l] (%n): %v");

    #ifndef AMETHYST_BUILD_DISTRIBUTION
        LoggerSinks[1]->set_pattern("[%I:%M:%S.%e] %^[%l] (%n): %v%$");
    #endif

    m_EngineLogger = std::make_shared<spdlog::logger>("Amethyst Engine", LoggerSinks.begin(), LoggerSinks.end());
    m_EngineLogger->set_level(spdlog::level::trace);

    m_GameLogger = std::make_shared<spdlog::logger>("Friday Night Funkin'", LoggerSinks.begin(), LoggerSinks.end());
    m_GameLogger->set_level(spdlog::level::trace);

    bIsInitialized = true;
}

void CLogging::Shutdown()
{
    m_EngineLogger.reset();
    m_GameLogger.reset();

    spdlog::drop_all();

    bIsInitialized = false;
}

std::string CLogging::GetTimestampString()
{
    const auto Now = std::chrono::floor<std::chrono::milliseconds>(std::chrono::system_clock::now());
    const std::chrono::zoned_time ZonedTime { std::chrono::current_zone(), Now };

    return std::format("{:%Y.%m.%d-%H.%M.%S}", ZonedTime);
}

std::filesystem::path CLogging::GetLogsDirectory()
{
    #ifndef AMETHYST_BUILD_DISTRIBUTION
        return std::filesystem::path(PROJECT_ROOT) / "Logs";
    #else
        return CPaths::GetLogsDirectory();
    #endif
}
