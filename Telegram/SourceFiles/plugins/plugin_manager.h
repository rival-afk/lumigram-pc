/*
This file is part of Lumigram Desktop.
Plugin lifecycle manager — mirrors PluginManager.java on Android.
*/
#pragma once

#include <memory>
#include <vector>
#include <map>
#include <functional>
#include <QtCore/QString>

namespace Plugins {

struct PluginHandle;
class PluginInstance;

enum class PluginState {
	Unloaded,
	Loaded,
	Error,
};

struct PluginInfo {
	QString id;
	QString version;
	QString path;
	PluginState state = PluginState::Unloaded;
};

class Manager {
public:
	static Manager &Instance();

	void scan(const QString &pluginsDir);
	bool load(const QString &pluginId);
	bool unload(const QString &pluginId);
	void dispatchUpdate(const char *name, int account, const char *json);

	std::vector<PluginInfo> list() const;
	PluginState state(const QString &pluginId) const;

private:
	Manager() = default;
	~Manager();

	std::map<QString, std::unique_ptr<PluginInstance>> _plugins;
};

} // namespace Plugins
