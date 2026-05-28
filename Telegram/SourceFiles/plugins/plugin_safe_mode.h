#pragma once

#include <QtCore/QString>
#include <QtCore/QSet>
#include <QtCore/QMap>

namespace Plugins {

class PluginSafeMode {
public:
	static auto Instance() -> PluginSafeMode &;

	void initialize(const QString &dataDir);

	bool isSafeMode() const;
	void enterSafeMode(const QString &crashedPluginId);
	void exitSafeMode();
	auto getLastCrashedPlugin() const -> QString;

	void recordCrash(const QString &pluginId);
	auto getCrashCount(const QString &pluginId) const -> int;
	void resetCrashCount(const QString &pluginId);
	bool hasCrashed(const QString &pluginId) const;
	void clearCrashHistory(const QString &pluginId);

private:
	PluginSafeMode() = default;
	~PluginSafeMode() = default;

	QString _dataDir;
	bool _safeMode = false;
	QString _lastCrashedPlugin;
	QSet<QString> _crashedPlugins;
	QMap<QString, int> _crashCounts;

	static constexpr auto kMaxCrashesBeforeSafe = 1;

	void load();
	void save();
	auto safeModePath() const -> QString;
};

} // namespace Plugins
