#include "plugins/plugin_manager.h"
#include "plugins/lumigram_plugin_api.h"
#include "plugins/plugin_manifest.h"
#include "plugins/permission_manager.h"
#include "plugins/plugin_logger.h"
#include "plugins/plugin_safe_mode.h"

#include <QtCore/QLibrary>
#include <QtCore/QDir>
#include <QtCore/QFileInfo>
#include <QtCore/QDebug>

namespace Plugins {

struct PluginInstance {
	QLibrary library;
	PluginInfo info;
	LumigramPluginFuncs funcs = {};
	std::shared_ptr<PluginManifest> manifest;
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

void Manager::initialize(const QString &pluginsDir, const QString &dataDir) {
	_pluginsDir = pluginsDir;
	_dataDir = dataDir;
	QDir().mkpath(pluginsDir);
	QDir().mkpath(dataDir);

	PermissionManager::Instance().initialize(dataDir + u"/lumigram"_q);
	PluginLogger::Instance().initialize(dataDir + u"/lumigram"_q);
	PluginSafeMode::Instance().initialize(dataDir + u"/lumigram"_q);

	PluginLogger::Instance().i(u"core"_q, u"Plugin system initialized"_q);

	if (PluginSafeMode::Instance().isSafeMode()) {
		PluginLogger::Instance().w(u"core"_q,
			u"Safe mode active. Last crash from: "_q
			+ PluginSafeMode::Instance().getLastCrashedPlugin());
	}
}

void Manager::scan() {
	QDir dir(_pluginsDir);
	if (!dir.exists()) {
		return;
	}

	PluginLogger::Instance().i(u"core"_q, u"Scanning plugins in: "_q + _pluginsDir);

	for (const auto &fi : dir.entryInfoList(QDir::Files | QDir::Dirs, QDir::Name)) {
		auto path = fi.absoluteFilePath();
		auto id = fi.completeBaseName();

		if (_plugins.find(id) != _plugins.end()) {
			continue;
		}

		auto manifest = std::make_shared<PluginManifest>();

		if (PluginArchiveParser::IsPluginFile(path)) {
			auto parsed = PluginArchiveParser::ParseManifest(path);
			if (parsed) {
				manifest = parsed;
			}
		} else if (fi.isFile() && (path.endsWith(u".so"_q)
			|| path.endsWith(u".dll"_q)
			|| path.endsWith(u".dylib"_q))) {
			manifest->id = id;
			manifest->type = PluginManifest::Type::Cpp;
			manifest->cppLibrary = path;
		} else if (fi.isDir()) {
			auto manifestFile = path + u"/lumigram-plugin.json"_q;
			if (QFileInfo::exists(manifestFile)) {
				*manifest = PluginManifest::FromJsonFile(manifestFile);
			} else {
				continue;
			}
		} else {
			continue;
		}

		if (PluginSafeMode::Instance().isSafeMode()) {
			PluginLogger::Instance().w(id, u"Skipped load (safe mode)"_q);
			auto inst = std::make_unique<PluginInstance>();
			inst->info.id = id;
			inst->info.name = manifest->name;
			inst->info.version = manifest->version;
			inst->info.path = path;
			inst->info.state = PluginState::Disabled;
			inst->manifest = manifest;
			_plugins[id] = std::move(inst);
			continue;
		}

		if (manifest->type == PluginManifest::Type::Cpp && !manifest->cppLibrary.isEmpty()) {
			auto inst = std::make_unique<PluginInstance>();
			inst->library.setFileName(manifest->cppLibrary);
			inst->info.id = id;
			inst->info.name = manifest->name;
			inst->info.version = manifest->version;
			inst->info.path = path;
			inst->manifest = manifest;

			if (!inst->library.load()) {
				PluginLogger::Instance().e(id, u"Failed to load library: "_q + inst->library.errorString());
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
				PluginLogger::Instance().e(id, u"Missing lumigram_plugin_init symbol"_q);
				inst->library.unload();
				inst->info.state = PluginState::Error;
				_plugins[id] = std::move(inst);
				continue;
			}

			inst->funcs = { init, on_load, on_unload, on_update };

			LumigramPluginInfo apiInfo;
			apiInfo.plugin_id = id.toUtf8().constData();
			apiInfo.plugin_version = manifest->version.toUtf8().constData();
			apiInfo.lumigram_version = "6.8.3";
			apiInfo.api_version = LUMIGRAM_PLUGIN_API_VERSION;

			if (!init(&apiInfo)) {
				PluginLogger::Instance().e(id, u"Plugin init returned false"_q);
				inst->library.unload();
				inst->info.state = PluginState::Error;
				_plugins[id] = std::move(inst);
				continue;
			}
			inst->info.state = PluginState::Installed;
			_plugins[id] = std::move(inst);
			PluginLogger::Instance().i(id, u"Plugin registered"_q);
		}
	}
}

bool Manager::load(const QString &pluginId) {
	auto it = _plugins.find(pluginId);
	if (it == _plugins.end()) {
		PluginLogger::Instance().w(pluginId, u"Not found"_q);
		return false;
	}
	auto &inst = it->second;

	if (PluginSafeMode::Instance().isSafeMode()) {
		PluginLogger::Instance().w(pluginId, u"Blocked by safe mode"_q);
		return false;
	}

	if (inst->info.state == PluginState::Running) {
		return true;
	}
	if (inst->info.state != PluginState::Installed) {
		return false;
	}

	auto fullState = PluginState::Running;

	if (inst->funcs.on_load && !inst->funcs.on_load()) {
		PluginLogger::Instance().e(pluginId, u"on_load returned false"_q);
		PluginSafeMode::Instance().recordCrash(pluginId);
		fullState = PluginState::Error;
	}

	inst->info.state = fullState;
	PluginLogger::Instance().i(pluginId, u"Plugin loaded"_q);
	return (fullState == PluginState::Running);
}

bool Manager::unload(const QString &pluginId) {
	auto it = _plugins.find(pluginId);
	if (it == _plugins.end()) {
		return false;
	}
	auto &inst = it->second;
	if (inst->info.state != PluginState::Running) {
		return true;
	}
	if (inst->funcs.on_unload) {
		inst->funcs.on_unload();
	}
	inst->info.state = PluginState::Installed;
	PluginLogger::Instance().i(pluginId, u"Plugin unloaded"_q);
	return true;
}

bool Manager::uninstall(const QString &pluginId) {
	auto it = _plugins.find(pluginId);
	if (it == _plugins.end()) {
		return false;
	}
	unload(pluginId);
	PermissionManager::Instance().revokeAll(pluginId);
	PluginSafeMode::Instance().clearCrashHistory(pluginId);
	_plugins.erase(it);
	PluginLogger::Instance().i(pluginId, u"Plugin uninstalled"_q);
	return true;
}

void Manager::dispatchUpdate(const char *name, int account, const char *json) {
	LumigramUpdate update{ name, account, json };
	for (auto &[id, inst] : _plugins) {
		if (inst->info.state == PluginState::Running && inst->funcs.on_update) {
			inst->funcs.on_update(&update);
		}
	}
}

auto Manager::list() const -> std::vector<PluginInfo> {
	auto result = std::vector<PluginInfo>();
	for (const auto &[id, inst] : _plugins) {
		result.push_back(inst->info);
	}
	return result;
}

auto Manager::state(const QString &pluginId) const -> PluginState {
	auto it = _plugins.find(pluginId);
	return (it == _plugins.end()) ? PluginState::Uninstalled : it->second->info.state;
}

} // namespace Plugins
