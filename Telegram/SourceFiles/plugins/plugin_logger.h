#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QDateTime>
#include <vector>
#include <memory>
#include <optional>

namespace Plugins {

class PluginLogger {
public:
	enum class Level {
		Debug = 0,
		Info = 1,
		Warning = 2,
		Error = 3,
		Fatal = 4,
	};

	enum class Category {
		PluginLoader = 0,
		PluginExecution = 1,
		Permissions = 2,
		UI = 3,
		Network = 4,
		Security = 5,
		General = 6,
	};

	struct Entry {
		int64_t id = 0;
		int64_t timestamp = 0;
		Level level = Level::Info;
		Category category = Category::General;
		QString pluginId;
		QString message;
		QString stackTrace;
	};

	static auto Instance() -> PluginLogger &;

	void initialize(const QString &dataDir);

	void log(Level level,
		Category category,
		const QString &pluginId,
		const QString &message,
		const QString &stackTrace = QString());

	void d(const QString &pluginId, const QString &message);
	void i(const QString &pluginId, const QString &message);
	void w(const QString &pluginId, const QString &message);
	void e(const QString &pluginId, const QString &message, const QString &stackTrace = QString());

	auto getLogs(
		std::optional<Level> minLevel,
		std::optional<Category> category,
		const QString &pluginId,
		int limit = 50,
		int offset = 0) const -> std::vector<Entry>;

	void clearAll();

	static auto LevelToString(Level level) -> const char *;
	static auto CategoryToString(Category category) -> const char *;
	static auto FormatEntry(const Entry &entry) -> QString;

private:
	PluginLogger() = default;
	~PluginLogger() = default;

	struct LogData {
		int64_t nextId = 1;
		std::vector<Entry> entries;
	};

	mutable LogData _data;
	QString _dataDir;
	bool _initialized = false;

	void trimExcess();
	auto logPath() const -> QString;
	void save() const;
	void load();
};

} // namespace Plugins
