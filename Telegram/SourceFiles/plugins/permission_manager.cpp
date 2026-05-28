#include "plugins/permission_manager.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDebug>

namespace Plugins {

namespace {

const auto kPermissions = {
	PermissionManager::PermissionInfo{ u"telegram.read_messages"_q,		u"Read Messages"_q,		u"Read any messages in any chats"_q,		PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.send_messages"_q,		u"Send Messages"_q,		u"Send messages on your behalf"_q,			PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.read_contacts"_q,		u"Read Contacts"_q,		u"Read your contact list"_q,				PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.modify_chats"_q,		u"Modify Chats"_q,		u"Create, delete, and modify chats"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"telegram.call"_q,				u"Make Calls"_q,		u"Initiate voice and video calls"_q,		PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.read_stories"_q,		u"Read Stories"_q,		u"View stories"_q,							PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"telegram.delete_messages"_q,	u"Delete Messages"_q,	u"Delete your or others' messages"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.ghost_mode"_q,		u"Ghost Mode"_q,		u"Hide online, typing, and read status"_q,	PermissionManager::Level::Normal },
	PermissionManager::PermissionInfo{ u"lumigram.spy_mode"_q,			u"Spy Mode"_q,			u"Save deleted messages, log calls"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.secret_storage"_q,	u"Secret Storage"_q,	u"Read/write encrypted secure vault"_q,		PermissionManager::Level::Sensitive },
	PermissionManager::PermissionInfo{ u"lumigram.external_network"_q,	u"External Network"_q,	u"Use own network connections (Tor, VPN)"_q, PermissionManager::Level::Sensitive },
};

} // namespace

auto PermissionManager::Instance() -> PermissionManager & {
	static PermissionManager instance;
	return instance;
}

void PermissionManager::initialize(const QString &dataDir) {
	_dataDir = dataDir;
	QDir().mkpath(dataDir);
	load();
}

auto PermissionManager::grantsPath() const -> QString {
	return _dataDir + u"/plugin_permissions.json"_q;
}

void PermissionManager::load() {
	QFile file(grantsPath());
	if (!file.open(QIODevice::ReadOnly)) {
		return;
	}
	auto doc = QJsonDocument::fromJson(file.readAll());
	if (!doc.isObject()) {
		return;
	}
	auto root = doc.object();
	for (auto it = root.begin(); it != root.end(); ++it) {
		auto arr = it.value().toArray();
		QSet<QString> perms;
		for (const auto &v : arr) {
			perms.insert(v.toString());
		}
		_grants[it.key()] = perms;
	}
}

void PermissionManager::save() {
	auto root = QJsonObject();
	for (auto it = _grants.begin(); it != _grants.end(); ++it) {
		auto arr = QJsonArray();
		for (const auto &p : it.value()) {
			arr.append(p);
		}
		root[it.key()] = arr;
	}
	QFile file(grantsPath());
	if (file.open(QIODevice::WriteOnly)) {
		file.write(QJsonDocument(root).toJson());
	}
}

bool PermissionManager::isGranted(const QString &pluginId, const QString &permissionId) const {
	auto it = _grants.find(pluginId);
	return (it != _grants.end()) && it->contains(permissionId);
}

void PermissionManager::grant(const QString &pluginId, const QString &permissionId) {
	_grants[pluginId].insert(permissionId);
	save();
}

void PermissionManager::revoke(const QString &pluginId, const QString &permissionId) {
	auto it = _grants.find(pluginId);
	if (it != _grants.end()) {
		it->remove(permissionId);
		save();
	}
}

void PermissionManager::revokeAll(const QString &pluginId) {
	_grants.remove(pluginId);
	save();
}

auto PermissionManager::getGrantedPermissions(const QString &pluginId) const -> QSet<QString> {
	auto it = _grants.find(pluginId);
	return (it != _grants.end()) ? *it : QSet<QString>();
}

auto PermissionManager::GetInfo(const QString &permissionId) -> const PermissionInfo * {
	for (const auto &p : kPermissions) {
		if (p.id == permissionId) {
			return &p;
		}
	}
	return nullptr;
}

auto PermissionManager::GetRegistry() -> const QMap<QString, PermissionInfo> & {
	static auto registry = [] {
		auto map = QMap<QString, PermissionInfo>();
		for (const auto &p : kPermissions) {
			map[p.id] = p;
		}
		return map;
	}();
	return registry;
}

auto PermissionManager::IsNormal(const QString &permissionId) -> bool {
	auto info = GetInfo(permissionId);
	return info && info->level == Level::Normal;
}

} // namespace Plugins
