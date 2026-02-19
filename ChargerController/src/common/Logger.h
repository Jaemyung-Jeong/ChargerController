#ifndef LOGGER_H
#define LOGGER_H

#include <QDebug>
#include <QDateTime>
#include <QString>

namespace Charger {

enum class LogLevel {
    Debug = 0,
    Info = 1,
    Warning = 2,
    Error = 3
};

class Logger {
public:
    static Logger& instance() {
        static Logger logger;
        return logger;
    }

    void setLogLevel(LogLevel level) {
        m_logLevel = level;
    }

    LogLevel logLevel() const {
        return m_logLevel;
    }

    static void log(LogLevel level, const QString& module, const QString& message) {
        // Check log level filter
        if (static_cast<int>(level) < static_cast<int>(instance().m_logLevel)) {
            return;
        }

        QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz");
        QString levelStr;

        switch (level) {
            case LogLevel::Debug:   levelStr = "DEBUG"; break;
            case LogLevel::Info:    levelStr = "INFO "; break;
            case LogLevel::Warning: levelStr = "WARN "; break;
            case LogLevel::Error:   levelStr = "ERROR"; break;
        }

        QString logLine = QString("[%1] [%2] [%3] %4")
                            .arg(timestamp)
                            .arg(levelStr)
                            .arg(module, -20)
                            .arg(message);

        qDebug().noquote() << logLine;
    }

    static void debug(const QString& module, const QString& message) {
        log(LogLevel::Debug, module, message);
    }

    static void info(const QString& module, const QString& message) {
        log(LogLevel::Info, module, message);
    }

    static void warning(const QString& module, const QString& message) {
        log(LogLevel::Warning, module, message);
    }

    static void error(const QString& module, const QString& message) {
        log(LogLevel::Error, module, message);
    }

private:
    Logger() : m_logLevel(LogLevel::Info) {}
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    LogLevel m_logLevel;
};

#define LOG_DEBUG(module, msg)   Charger::Logger::debug(module, msg)
#define LOG_INFO(module, msg)    Charger::Logger::info(module, msg)
#define LOG_WARNING(module, msg) Charger::Logger::warning(module, msg)
#define LOG_ERROR(module, msg)   Charger::Logger::error(module, msg)

} // namespace Charger

#endif // LOGGER_H
