#pragma once

#ifndef EARENDIL_CORE_COMMON_LOGGER_H
#define EARENDIL_CORE_COMMON_LOGGER_H

#include <common/EarendilExport.h> // EARENDIL_API
#include <common/GeneratedPlatformDefines.h> // EARENDIL_DEBUG
#include <common/Asserts.h> // NO_OP

#include <memory> // std::shared_ptr
#include <string> // std::string

#define FMT_UNICODE 0
#include <spdlog/spdlog.h>
#include <spdlog/sinks/basic_file_sink.h>


namespace Earendil
{
	class Logger final
	{
	public:
		[[nodiscard]] EARENDIL_API static std::shared_ptr<spdlog::logger> GetLoggerInstance(const std::string &LoggerName);

	private:
		Logger() = delete;
	};
}

#if defined(EARENDIL_DEBUG)
#define LOG_DEBUG(LoggerName, ...) \
	{ \
		if (auto earendil_logger_instance{Earendil::Logger::GetLoggerInstance((LoggerName))}) \
		{ \
			earendil_logger_instance->debug(__VA_ARGS__); \
		} \
	}
#else
#define LOG_DEBUG(LoggerName, ...) NO_OP
#endif

#define LOG_INFO(LoggerName, ...) \
	{ \
		if (auto earendil_logger_instance{Earendil::Logger::GetLoggerInstance((LoggerName))}) \
		{ \
			earendil_logger_instance->info(__VA_ARGS__); \
		} \
	}

#define LOG_WARN(LoggerName, ...) \
	{ \
		if (auto earendil_logger_instance{Earendil::Logger::GetLoggerInstance((LoggerName))}) \
		{ \
			earendil_logger_instance->warn(__VA_ARGS__); \
		} \
	}

#define LOG_ERROR(LoggerName, ...) \
	{ \
		if (auto earendil_logger_instance{Earendil::Logger::GetLoggerInstance((LoggerName))}) \
		{ \
			earendil_logger_instance->error(__VA_ARGS__); \
		} \
	}

#define LOG_ERROR_BREAK(LoggerName, ...) \
	LOG_ERROR(LoggerName, __VA_ARGS__); \
	BREAK_DEBUG();
	

#endif // EARENDIL_CORE_COMMON_LOGGER_H