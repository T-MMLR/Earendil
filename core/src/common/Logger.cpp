#include <common/Logger.h>
#include <common/GeneratedPlatformDefines.h> // EARENDIL_PLATFORM_WINDOWS

#include <spdlog/sinks/stdout_color_sinks.h> // stdout_color_sink_mt
#include <spdlog/sinks/basic_file_sink.h> // basic_file_sink_mt

#if defined(EARENDIL_PLATFORM_WINDOWS)
#include <spdlog/sinks/msvc_sink.h> // msvc_sink_mt
#endif


std::shared_ptr<spdlog::logger> Earendil::Logger::GetLoggerInstance(const std::string& LoggerName)
{
	std::shared_ptr<spdlog::logger> LoggerInstance{ spdlog::get(LoggerName) };
	if (LoggerInstance)
	{
		return LoggerInstance;
	}

	std::vector<spdlog::sink_ptr> sinks;
	sinks.reserve(2);
	sinks.push_back(std::make_shared<spdlog::sinks::stdout_color_sink_mt>());
	sinks.push_back(std::make_shared<spdlog::sinks::basic_file_sink_mt>("logs/log_" + LoggerName + ".txt"));
#if defined(EARENDIL_PLATFORM_WINDOWS)
	// Redirects output to debug stream, available in Visual Studio's debug output window
	sinks.push_back(std::make_shared<spdlog::sinks::msvc_sink_mt>(true));
#endif
	std::shared_ptr<spdlog::logger> combined_logger{ std::make_shared<spdlog::logger>(LoggerName, begin(sinks), end(sinks)) };
	spdlog::register_logger(combined_logger);

	return combined_logger;
}
