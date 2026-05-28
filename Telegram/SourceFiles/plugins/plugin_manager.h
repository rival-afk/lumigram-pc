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
	Uninstalled,
	Installed,
	Validating,
	Loading,
	Running,
	Error,
	Disabled,
};

struct PluginInfo {
	QString id;
	QString name;
	QString version;
	QString path;
	PluginState state = PluginState::Uninstalled;
};

struct HookResult {
	bool handled = false;
	QByteArray data;

	static auto Pass() -> HookResult { return { false, {} }; }
	static auto Handled(const QByteArray &data = {}) -> HookResult { return { true, data }; }
};

class Manager {
public:
	static Manager &Instance();

	void initialize(const QString &pluginsDir, const QString &dataDir);
	void scan();
	bool load(const QString &pluginId);
	bool unload(const QString &pluginId);
	bool uninstall(const QString &pluginId);

	void dispatchUpdate(const char *name, int account, const char *json);

	auto list() const -> std::vector<PluginInfo>;
	auto state(const QString &pluginId) const -> PluginState;

private:
	Manager() = default;
	~Manager();

	std::map<QString, std::unique_ptr<PluginInstance>> _plugins;
	QString _pluginsDir;
	QString _dataDir;
};

} // namespace Plugins
