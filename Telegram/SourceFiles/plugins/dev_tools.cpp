#include "plugins/dev_tools.h"
#include "plugins/message_details_box.h"

#include "ui/widgets/popup_menu.h"
#include "ui/toast/toast.h"
#include "window/window_session_controller.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "data/data_chat.h"
#include "data/data_channel.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "core/application.h"
#include "styles/style_menu_icons.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QClipboard>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QJsonArray>
#include <QtCore/QDateTime>

namespace Plugins {
namespace DevTools {
namespace {

void copyText(const QString &text, const QString &feedback) {
	QGuiApplication::clipboard()->setText(text);
	if (!feedback.isEmpty()) {
		Core::App().showToast(feedback);
	}
}

QString buildMessageJson(not_null<HistoryItem*> item) {
	auto obj = QJsonObject();
	const auto peer = item->history()->peer;

	obj["message_id"] = item->id.bare;
	obj["peer_id"] = static_cast<qint64>(peer->id.value);

	if (peer->isUser()) {
		obj["peer_type"] = QString("user");
		obj["user_id"] = static_cast<qint64>(peer->asUser()->id.value);
		obj["access_hash"] = static_cast<qint64>(peer->accessHash());
	} else if (peer->isChat()) {
		obj["peer_type"] = QString("chat");
		obj["chat_id"] = static_cast<qint64>(peer->asChat()->id.value);
	} else if (peer->isChannel()) {
		obj["peer_type"] = QString("channel");
		obj["channel_id"] = static_cast<qint64>(peer->asChannel()->id.value);
		obj["access_hash"] = static_cast<qint64>(peer->accessHash());
	}

	obj["date"] = QDateTime::fromSecsSinceEpoch(item->date()).toString(Qt::ISODate);
	obj["date_unix"] = item->date();
	obj["is_edited"] = item->isEditHide() ? false : (item->editDate() > 0);
	if (item->editDate() > 0) {
		obj["edit_date"] = QDateTime::fromSecsSinceEpoch(item->editDate()).toString(Qt::ISODate);
	}

	if (const auto fwd = item->forwardInfo()) {
		auto fwdObj = QJsonObject();
		fwdObj["from_peer_id"] = static_cast<qint64>(fwd->peer->id.value);
		fwdObj["from_channel_id"] = static_cast<qint64>(fwd->channelId);
		fwdObj["from_message_id"] = fwd->channelPostId;
		fwdObj["date"] = fwd->date;
		obj["forward"] = fwdObj;
	}

	obj["has_replies"] = item->repliesCount() > 0;
	obj["replies_count"] = item->repliesCount();
	obj["replies_peer_id"] = static_cast<qint64>(item->repliesPeerId().value);

	obj["views"] = item->viewsCount();
	obj["forwards"] = item->forwardsCount();

	if (const auto media = item->media()) {
		auto mediaObj = QJsonObject();
		if (const auto doc = media->document()) {
			mediaObj["type"] = QString("document");
			mediaObj["document_id"] = static_cast<qint64>(doc->id);
			mediaObj["access_hash"] = static_cast<qint64>(doc->accessHash);
			mediaObj["dc_id"] = doc->dc;
			mediaObj["file_size"] = static_cast<qint64>(doc->size);
			mediaObj["mime_type"] = QString(doc->mimeString());
		} else if (const auto photo = media->photo()) {
			mediaObj["type"] = QString("photo");
			mediaObj["photo_id"] = static_cast<qint64>(photo->id);
			mediaObj["access_hash"] = static_cast<qint64>(photo->accessHash);
		} else if (media->webpage()) {
			mediaObj["type"] = QString("webpage");
		}
		obj["media"] = mediaObj;
	}

	obj["group_id"] = item->groupId()
		? static_cast<qint64>(item->groupId())
		: QJsonValue::Null;
	obj["is_pinned"] = item->isPinned();
	obj["is_mentioned"] = item->mentionsMe();
	obj["has_reactions"] = item->reactions().hasSenders();
	obj["ttl_seconds"] = item->ttl();

	const auto postAuthor = item->author();
	obj["from_id"] = postAuthor
		? static_cast<qint64>(postAuthor->id.value)
		: QJsonValue::Null;

	return QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Indented));
}

} // namespace

void AddContextMenuItems(
		not_null<Ui::PopupMenu*> menu,
		not_null<HistoryItem*> item,
		not_null<Window::SessionController*> controller) {
	const auto peer = item->history()->peer;
	const auto msgId = item->id;
	const auto peerId = peer->id.value;
	const auto accessHash = peer->accessHash();
	const auto rawJson = buildMessageJson(item);

	menu->addAction("Details", [=] {
		ShowDetails(item, controller);
	});

	menu->addSeparator();

	menu->addAction("Copy Message ID", [=] {
		copyText(QString::number(msgId.bare), "Message ID copied");
	});
	menu->addAction("Copy Peer ID", [=] {
		copyText(QString::number(peerId), "Peer ID copied");
	});
	menu->addAction("Copy Full ID (peer_msg)", [=] {
		copyText(QString::number(peerId) + "_" + QString::number(msgId.bare), "Full ID copied");
	});

	if (peer->isUser()) {
		menu->addAction("Copy User ID", [user = peer->asUser()] {
			copyText(QString::number(user->id.value), "User ID copied");
		});
	} else if (peer->isChat()) {
		menu->addAction("Copy Chat ID", [chat = peer->asChat()] {
			copyText(QString::number(chat->id.value), "Chat ID copied");
		});
	} else if (peer->isChannel()) {
		menu->addAction("Copy Channel ID", [channel = peer->asChannel()] {
			copyText(QString::number(channel->id.value), "Channel ID copied");
		});
	}

	if (accessHash) {
		menu->addAction("Copy Access Hash", [=] {
			copyText(QString::number(accessHash), "Access hash copied");
		});
	}

	if (const auto media = item->media()) {
		if (const auto doc = media->document()) {
			menu->addAction("Copy Document ID", [=] {
				copyText(QString::number(doc->id), "Document ID copied");
			});
			menu->addAction("Copy Document Access Hash", [=] {
				copyText(QString::number(doc->accessHash), "Access hash copied");
			});
			if (doc->dc) {
				menu->addAction("Copy DC ID", [dc = doc] {
					copyText(QString::number(dc->dc), "DC ID copied");
				});
			}
		}
		if (const auto photo = media->photo()) {
			menu->addAction("Copy Photo ID", [=] {
				copyText(QString::number(photo->id), "Photo ID copied");
			});
			menu->addAction("Copy Photo Access Hash", [=] {
				copyText(QString::number(photo->accessHash), "Access hash copied");
			});
		}
	}

	if (item->groupId()) {
		menu->addAction("Copy Group ID", [=] {
			copyText(QString::number(item->groupId()), "Group ID copied");
		});
	}

	menu->addSeparator();

	menu->addAction("Copy Message JSON", [=] {
		copyText(rawJson, "Message JSON copied to clipboard");
	});
}

void ShowDetails(
		not_null<HistoryItem*> item,
		not_null<Window::SessionController*> controller) {
	controller->show(Box<MessageDetailsBox>(item, controller));
}

} // namespace DevTools
} // namespace Plugins
