#include "plugins/plugin_logger.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>
#include <algorithm>

namespace Plugins {

namespace {

constexpr auto kMaxEntries = 10000;

} // namespace

auto PluginLogger::Instance() -> PluginLogger & {
	static PluginLogger instance;
	return instance;
}

void PluginLogger::initialize(const QString &dataDir) {
	if (_initialized) return;
	_dataDir = dataDir;
	QDir().mkpath(dataDir);
	load();
	_initialized = true;
}

auto PluginLogger::logPath() const -> QString {
	return _dataDir + u"/plugin_logs.json"_q;
}

void PluginLogger::load() {
	QFile file(logPath());
	if (!file.open(QIODevice::ReadOnly)) {
		return;
	}
	auto doc = QJsonDocument::fromJson(file.readAll());
	if (!doc.isArray()) {
		return;
	}
	auto arr = doc.array();
	for (const auto &v : arr) {
		auto obj = v.toObject();
		auto entry = Entry();
		entry.id = obj.value(u"id"_q).toVariant().toLongLong();
		entry.timestamp = obj.value(u"ts"_q).toVariant().toLongLong();
		entry.level = static_cast<Level>(obj.value(u"level"_q).toInt(1));
		entry.category = static_cast<Category>(obj.value(u"cat"_q).toInt(6));
		entry.pluginId = obj.value(u"pid"_q).toString();
		entry.message = obj.value(u"msg"_q).toString();
		entry.stackTrace = obj.value(u"st"_q).toString();
		_data.entries.push_back(entry);
	}
	if (!_data.entries.empty()) {
		_data.nextId = _data.entries.back().id + 1;
	}
}

void PluginLogger::save() const {
	auto arr = QJsonArray();
	for (const auto &e : _data.entries) {
		auto obj = QJsonObject();
		obj[u"id"_q] = static_cast<double>(e.id);
		obj[u"ts"_q] = static_cast<double>(e.timestamp);
		obj[u"level"_q] = static_cast<int>(e.level);
		obj[u"cat"_q] = static_cast<int>(e.category);
		obj[u"pid"_q] = e.pluginId;
		obj[u"msg"_q] = e.message;
		if (!e.stackTrace.isEmpty()) {
			obj[u"st"_q] = e.stackTrace;
		}
		arr.append(obj);
	}
	QFile file(logPath());
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(arr).toJson());
	}
}

void PluginLogger::log(Level level, Category category,
	const QString &pluginId, const QString &message,
	const QString &stackTrace) {
	auto entry = Entry();
	entry.id = _data.nextId++;
	entry.timestamp = QDateTime::currentSecsSinceEpoch();
	entry.level = level;
	entry.category = category;
	entry.pluginId = pluginId;
	entry.message = message;
	entry.stackTrace = stackTrace;
	_data.entries.push_back(entry);
	trimExcess();
	save();
}

void PluginLogger::d(const QString &pluginId, const QString &message) {
	log(Level::Debug, Category::General, pluginId, message);
}

void PluginLogger::i(const QString &pluginId, const QString &message) {
	log(Level::Info, Category::General, pluginId, message);
}

void PluginLogger::w(const QString &pluginId, const QString &message) {
	log(Level::Warning, Category::General, pluginId, message);
}

void PluginLogger::e(const QString &pluginId, const QString &message, const QString &stackTrace) {
	log(Level::Error, Category::General, pluginId, message, stackTrace);
}

void PluginLogger::trimExcess() {
	if (_data.entries.size() <= kMaxEntries) {
		return;
	}
	auto toRemove = _data.entries.size() - kMaxEntries;
	_data.entries.erase(
		_data.entries.begin(),
		_data.entries.begin() + toRemove);
}

auto PluginLogger::getLogs(
	std::optional<Level> minLevel,
	std::optional<Category> category,
	const QString &pluginId,
	int limit,
	int offset) const -> std::vector<Entry> {
	auto result = std::vector<Entry>();
	for (auto it = _data.entries.rbegin(); it != _data.entries.rend(); ++it) {
		if (minLevel.has_value() && it->level < minLevel.value()) continue;
		if (category.has_value() && it->category != category.value()) continue;
		if (!pluginId.isEmpty() && it->pluginId != pluginId) continue;
		if (offset > 0) {
			--offset;
			continue;
		}
		result.push_back(*it);
		if (limit > 0 && result.size() >= static_cast<size_t>(limit)) {
			break;
		}
	}
	return result;
}

void PluginLogger::clearAll() {
	_data.entries.clear();
	_data.nextId = 1;
	save();
}

auto PluginLogger::LevelToString(Level level) -> const char * {
	switch (level) {
	case Level::Debug: return "DEBUG";
	case Level::Info: return "INFO";
	case Level::Warning: return "WARNING";
	case Level::Error: return "ERROR";
	case Level::Fatal: return "FATAL";
	}
	return "UNKNOWN";
}

auto PluginLogger::CategoryToString(Category category) -> const char * {
	switch (category) {
	case Category::PluginLoader: return "PLUGIN_LOADER";
	case Category::PluginExecution: return "PLUGIN_EXECUTION";
	case Category::Permissions: return "PERMISSIONS";
	case Category::UI: return "UI";
	case Category::Network: return "NETWORK";
	case Category::Security: return "SECURITY";
	case Category::General: return "GENERAL";
	}
	return "UNKNOWN";
}

auto PluginLogger::FormatEntry(const Entry &entry) -> QString {
	auto ts = QDateTime::fromSecsSinceEpoch(entry.timestamp).toString(u"yyyy-MM-dd HH:mm:ss"_q);
	auto result = u"[%1][%2] "_q
		.arg(LevelToString(entry.level))
		.arg(CategoryToString(entry.category));
	if (!entry.pluginId.isEmpty()) {
		result += u"(" + entry.pluginId + u") "_q;
	}
	result += entry.message;
	if (!entry.stackTrace.isEmpty()) {
		result += u"\n"_q + entry.stackTrace;
	}
	return result;
}

} // namespace Plugins
