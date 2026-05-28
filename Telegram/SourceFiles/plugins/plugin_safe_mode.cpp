#include "plugins/plugin_safe_mode.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>

namespace Plugins {

auto PluginSafeMode::Instance() -> PluginSafeMode & {
	static PluginSafeMode instance;
	return instance;
}

void PluginSafeMode::initialize(const QString &dataDir) {
	_dataDir = dataDir;
	QDir().mkpath(dataDir);
	load();
}

auto PluginSafeMode::safeModePath() const -> QString {
	return _dataDir + u"/plugin_safe_mode.json"_q;
}

void PluginSafeMode::load() {
	QFile file(safeModePath());
	if (!file.open(QIODevice::ReadOnly)) {
		return;
	}
	auto doc = QJsonDocument::fromJson(file.readAll());
	if (!doc.isObject()) {
		return;
	}
	auto root = doc.object();
	_safeMode = root.value(u"safe_mode"_q).toBool(false);
	_lastCrashedPlugin = root.value(u"last_crash"_q).toString();

	auto crashed = root.value(u"crashed"_q).toArray();
	for (const auto &v : crashed) {
		_crashedPlugins.insert(v.toString());
	}

	auto counts = root.value(u"counts"_q).toObject();
	for (auto it = counts.begin(); it != counts.end(); ++it) {
		_crashCounts[it.key()] = it.value().toInt(0);
	}
}

void PluginSafeMode::save() {
	auto root = QJsonObject();
	root[u"safe_mode"_q] = _safeMode;
	root[u"last_crash"_q] = _lastCrashedPlugin;

	auto crashed = QJsonArray();
	for (const auto &p : _crashedPlugins) {
		crashed.append(p);
	}
	root[u"crashed"_q] = crashed;

	auto counts = QJsonObject();
	for (auto it = _crashCounts.begin(); it != _crashCounts.end(); ++it) {
		counts[it.key()] = it.value();
	}
	root[u"counts"_q] = counts;

	QFile file(safeModePath());
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(root).toJson());
	}
}

bool PluginSafeMode::isSafeMode() const {
	return _safeMode;
}

void PluginSafeMode::enterSafeMode(const QString &crashedPluginId) {
	_safeMode = true;
	_lastCrashedPlugin = crashedPluginId;
	save();
}

void PluginSafeMode::exitSafeMode() {
	_safeMode = false;
	_lastCrashedPlugin.clear();
	save();
}

auto PluginSafeMode::getLastCrashedPlugin() const -> QString {
	return _lastCrashedPlugin;
}

void PluginSafeMode::recordCrash(const QString &pluginId) {
	_crashCounts[pluginId]++;
	_crashedPlugins.insert(pluginId);

	if (_crashCounts[pluginId] >= kMaxCrashesBeforeSafe) {
		enterSafeMode(pluginId);
	}
	save();
}

auto PluginSafeMode::getCrashCount(const QString &pluginId) const -> int {
	return _crashCounts.value(pluginId, 0);
}

void PluginSafeMode::resetCrashCount(const QString &pluginId) {
	_crashCounts.remove(pluginId);
	save();
}

bool PluginSafeMode::hasCrashed(const QString &pluginId) const {
	return _crashedPlugins.contains(pluginId);
}

void PluginSafeMode::clearCrashHistory(const QString &pluginId) {
	_crashedPlugins.remove(pluginId);
	_crashCounts.remove(pluginId);
	save();
}

} // namespace Plugins
