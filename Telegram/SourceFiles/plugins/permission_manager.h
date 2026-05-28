#pragma once

#include <QtCore/QString>
#include <QtCore/QStringList>
#include <QtCore/QMap>
#include <QtCore/QSet>
#include <memory>

namespace Plugins {

class PermissionManager {
public:
	enum class Level {
		Normal = 0,
		Sensitive = 1,
		Dangerous = 2,
	};

	struct PermissionInfo {
		QString id;
		QString displayName;
		QString description;
		Level level = Level::Normal;
	};

	static auto Instance() -> PermissionManager &;

	void initialize(const QString &dataDir);
	bool isGranted(const QString &pluginId, const QString &permissionId) const;
	void grant(const QString &pluginId, const QString &permissionId);
	void revoke(const QString &pluginId, const QString &permissionId);
	void revokeAll(const QString &pluginId);
	auto getGrantedPermissions(const QString &pluginId) const -> QSet<QString>;

	static auto GetInfo(const QString &permissionId) -> const PermissionInfo *;
	static auto GetRegistry() -> const QMap<QString, PermissionInfo> &;

	static auto IsNormal(const QString &permissionId) -> bool;

private:
	PermissionManager() = default;
	~PermissionManager() = default;

	QString _dataDir;
	QMap<QString, QSet<QString>> _grants;

	void load();
	void save();
	auto grantsPath() const -> QString;
};

} // namespace Plugins
