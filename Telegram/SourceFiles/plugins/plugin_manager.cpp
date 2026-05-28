/*
This file is part of Lumigram Desktop.
Plugin lifecycle manager implementation.
*/
#include "plugins/plugin_manager.h"
#include "plugins/lumigram_plugin_api.h"

#include <QtCore/QLibrary>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QDebug>

namespace Plugins {

struct PluginInstance {
	QLibrary library;
	PluginInfo info;
	LumigramPluginFuncs funcs = {};
};

Manager &Manager::Instance() {
	static Manager instance;
	return instance;
}

Manager::~Manager() {
	for (auto &[id, inst] : _plugins) {
		if (inst->funcs.on_unload) {
			inst->funcs.on_unload();
		}
	}
}

void Manager::scan(const QString &pluginsDir) {
	QDir dir(pluginsDir);
	if (!dir.exists()) {
		return;
	}
	for (const auto &fi : dir.entryInfoList({"*.so", "*.dll", "*.dylib"}, QDir::Files)) {
		const auto id = fi.completeBaseName();
		if (_plugins.find(id) != _plugins.end()) {
			continue;
		}
		auto inst = std::make_unique<PluginInstance>();
		inst->library.setFileName(fi.absoluteFilePath());
		inst->info.id = id;
		inst->info.path = fi.absoluteFilePath();

		if (!inst->library.load()) {
			qWarning() << "[lumigram] Failed to load plugin:" << id << inst->library.errorString();
			inst->info.state = PluginState::Error;
			_plugins[id] = std::move(inst);
			continue;
		}

		auto init = reinterpret_cast<LumigramPluginInitFunc>(
			inst->library.resolve("lumigram_plugin_init"));
		auto on_load = reinterpret_cast<LumigramPluginOnLoadFunc>(
			inst->library.resolve("lumigram_plugin_on_load"));
		auto on_unload = reinterpret_cast<LumigramPluginOnUnloadFunc>(
			inst->library.resolve("lumigram_plugin_on_unload"));
		auto on_update = reinterpret_cast<LumigramPluginOnUpdateFunc>(
			inst->library.resolve("lumigram_plugin_on_update"));

		if (!init) {
			qWarning() << "[lumigram] Plugin missing lumigram_plugin_init:" << id;
			inst->library.unload();
			inst->info.state = PluginState::Error;
			_plugins[id] = std::move(inst);
			continue;
		}

		inst->funcs = { init, on_load, on_unload, on_update };

		LumigramPluginInfo info;
		info.plugin_id = id.toUtf8().constData();
		info.plugin_version = "1.0";
		info.lumigram_version = "6.8.3";
		info.api_version = LUMIGRAM_PLUGIN_API_VERSION;

		if (!init(&info)) {
			qWarning() << "[lumigram] Plugin init failed:" << id;
			inst->library.unload();
			inst->info.state = PluginState::Error;
			_plugins[id] = std::move(inst);
			continue;
		}
		inst->info.state = PluginState::Unloaded;
		_plugins[id] = std::move(inst);
		qInfo() << "[lumigram] Plugin registered:" << id;
	}
}

bool Manager::load(const QString &pluginId) {
	auto it = _plugins.find(pluginId);
	if (it == _plugins.end()) {
		return false;
	}
	auto &inst = it->second;
	if (inst->info.state == PluginState::Loaded) {
		return true;
	}
	if (inst->funcs.on_load && !inst->funcs.on_load()) {
		inst->info.state = PluginState::Error;
		return false;
	}
	inst->info.state = PluginState::Loaded;
	return true;
}

bool Manager::unload(const QString &pluginId) {
	auto it = _plugins.find(pluginId);
	if (it == _plugins.end()) {
		return false;
	}
	auto &inst = it->second;
	if (inst->info.state != PluginState::Loaded) {
		return true;
	}
	if (inst->funcs.on_unload) {
		inst->funcs.on_unload();
	}
	inst->info.state = PluginState::Unloaded;
	return true;
}

void Manager::dispatchUpdate(const char *name, int account, const char *json) {
	LumigramUpdate update{ name, account, json };
	for (auto &[id, inst] : _plugins) {
		if (inst->info.state == PluginState::Loaded && inst->funcs.on_update) {
			inst->funcs.on_update(&update);
		}
	}
}

std::vector<PluginInfo> Manager::list() const {
	std::vector<PluginInfo> result;
	for (const auto &[id, inst] : _plugins) {
		result.push_back(inst->info);
	}
	return result;
}

PluginState Manager::state(const QString &pluginId) const {
	auto it = _plugins.find(pluginId);
	return (it == _plugins.end()) ? PluginState::Unloaded : it->second->info.state;
}

} // namespace Plugins
