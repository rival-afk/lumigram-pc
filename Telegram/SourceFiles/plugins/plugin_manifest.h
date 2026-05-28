#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <vector>

namespace Plugins {

struct PluginManifest {
	QString id;
	QString name;
	QString version;
	QString author;
	QString description;
	int minSdk = 26;
	QString minLumigramVersion = u"1.0.0"_q;

	enum class Type {
		Python,
		Cpp,
	};
	Type type = Type::Cpp;

	QString entryPoint;
	QString cppLibrary;
	QString requirementsFile;
	int priority = 0;
	QString signer;
	QString signatureAlgorithm;

	QStringList permissions;
	QStringList optionalPermissions;
	QStringList modules;
	QStringList pythonRequirements;

	static auto FromJson(const QByteArray &json, const QString &defaultId) -> PluginManifest;
	static auto FromJsonFile(const QString &path) -> PluginManifest;
};

struct PluginLifecycle {
	enum State {
		Uninstalled,
		Installed,
		Validating,
		Loading,
		Running,
		Error,
		Disabled,
	};
};

class PluginArchiveParser {
public:
	static auto IsPluginFile(const QString &path) -> bool;
	static auto ParseManifest(const QString &archivePath) -> std::shared_ptr<PluginManifest>;
};

} // namespace Plugins
