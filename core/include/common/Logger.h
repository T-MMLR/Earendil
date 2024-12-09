#pragma once

#ifndef EARENDIL_CORE_COMMON_LOGGER_H
#define EARENDIL_CORE_COMMON_LOGGER_H

#include <common/EarendilExport.h> // EARENDIL_API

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

#endif // EARENDIL_CORE_COMMON_LOGGER_H