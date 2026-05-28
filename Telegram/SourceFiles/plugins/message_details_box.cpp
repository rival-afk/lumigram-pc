#include "plugins/message_details_box.h"

#include "ui/widgets/labels.h"
#include "ui/widgets/buttons.h"
#include "ui/widgets/scroll_area.h"
#include "ui/text/text_utilities.h"
#include "ui/toast/toast.h"
#include "window/window_session_controller.h"
#include "data/data_session.h"
#include "data/data_peer.h"
#include "data/data_user.h"
#include "data/data_chat.h"
#include "data/data_channel.h"
#include "data/data_document.h"
#include "data/data_media_types.h"
#include "data/data_message_reactions.h"
#include "data/data_forum_topic.h"
#include "core/application.h"
#include "lang/lang_keys.h"
#include "styles/style_layers.h"
#include "styles/style_boxes.h"

#include <QtGui/QGuiApplication>
#include <QtGui/QClipboard>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QDateTime>

namespace Plugins {
namespace {

void copyText(const QString &text, const QString &feedback) {
	QGuiApplication::clipboard()->setText(text);
	if (!feedback.isEmpty()) {
		Core::App().showToast(feedback);
	}
}

QString peerTypeName(not_null<PeerData*> peer) {
	if (peer->isUser()) return "User";
	if (peer->isChat()) return "Group";
	if (peer->isChannel()) {
		return peer->asChannel()->isMegagroup() ? "Supergroup" : "Channel";
	}
	return "Unknown";
}

} // namespace

MessageDetailsBox::MessageDetailsBox(
	QWidget*,
	not_null<HistoryItem*> item,
	not_null<Window::SessionController*> controller)
: _item(item)
, _controller(controller) {
}

void MessageDetailsBox::addField(
		not_null<QVBoxLayout*> layout,
		const QString &label,
		const QString &value,
		bool copyable) {
	auto row = object_ptr<Ui::RpWidget>(this);
	auto labelWidget = Ui::CreateChild<Ui::FlatLabel>(
		row.data(),
		label,
		st::boxLabel);
	auto valueWidget = Ui::CreateChild<Ui::FlatLabel>(
		row.data(),
		value.isEmpty() ? QString("—") : value,
		st::boxLabel);

	auto valueMinWidth = valueWidget->textMaxWidth();
	auto height = st::boxLabel.style.font->height * 2 + st::boxPadding.top() + st::boxPadding.bottom();

	row->resize(st::boxWideWidth, height);
	labelWidget->resizeToWidth(st::boxWideWidth - st::boxPadding.left() * 2);
	valueWidget->resizeToWidth(st::boxWideWidth - st::boxPadding.left() * 2);

	labelWidget->move(st::boxPadding.left(), st::boxPadding.top());
	valueWidget->move(st::boxPadding.left(), st::boxPadding.top() + st::boxLabel.style.font->height + 2);

	labelWidget->setTextColorOverride(style::palette::textFg->c);

	if (copyable && !value.isEmpty()) {
		valueWidget->setCursor(style::cur_pointer);
		valueWidget->setClickableByMouse(true);
		valueWidget->setAttribute(Qt::WA_TransparentForMouseEvents, false);
		valueWidget->events() | rpl::filter([=](not_null<QEvent*> e) {
			return e->type() == QEvent::MouseButtonRelease;
		}) | rpl::start_with_next([=] {
			copyText(value, "Copied: " + value.left(40));
		}, valueWidget->lifetime());
	}

	layout->addWidget(std::move(row));
}

void MessageDetailsBox::prepare() {
	setTitle("Message Details");

	const auto peer = _item->history()->peer;
	const auto msgId = _item->id;
	const auto peerId = peer->id.value;

	auto scroll = setInnerWidget(
		object_ptr<Ui::ScrollArea>(this, st::boxScroll),
		st::boxScroll);
	auto inner = scroll->setOwnedWidget(
		object_ptr<Ui::RpWidget>(this));
	auto layout = Ui::CreateChild<QVBoxLayout>(inner.data());
	layout->setContentsMargins(st::boxPadding, st::boxPadding, st::boxPadding, st::boxPadding);
	layout->setSpacing(st::boxPadding.bottom());

	addField(layout, "Message ID", QString::number(msgId.bare), true);
	addField(layout, "Peer ID", QString::number(peerId), true);
	addField(layout, "Peer Type", peerTypeName(peer));

	if (peer->isUser()) {
		addField(layout, "User ID", QString::number(peer->asUser()->id.value), true);
	} else if (peer->isChat()) {
		addField(layout, "Chat ID", QString::number(peer->asChat()->id.value), true);
	} else if (peer->isChannel()) {
		addField(layout, "Channel ID", QString::number(peer->asChannel()->id.value), true);
	}

	if (const auto hash = peer->accessHash()) {
		addField(layout, "Access Hash", QString::number(hash), true);
	}

	addField(layout, "Date",
		QDateTime::fromSecsSinceEpoch(_item->date()).toString("yyyy-MM-dd HH:mm:ss"), true);
	addField(layout, "Date (Unix)", QString::number(_item->date()), true);

	if (!_item->isEditHide() && _item->editDate() > 0) {
		addField(layout, "Edit Date",
			QDateTime::fromSecsSinceEpoch(_item->editDate()).toString("yyyy-MM-dd HH:mm:ss"), true);
		addField(layout, "Edit Date (Unix)", QString::number(_item->editDate()), true);
	}

	if (const auto fwd = _item->forwardInfo()) {
		addField(layout, "Forward From Peer ID", QString::number(fwd->peer->id.value), true);
		addField(layout, "Forward From Channel ID", QString::number(fwd->channelId), true);
		addField(layout, "Forward Original Msg ID", QString::number(fwd->channelPostId), true);
		addField(layout, "Forward Date",
			QDateTime::fromSecsSinceEpoch(fwd->date).toString("yyyy-MM-dd HH:mm:ss"), true);
	}

	if (_item->repliesCount() > 0) {
		addField(layout, "Replies Count", QString::number(_item->repliesCount()));
		addField(layout, "Replies Peer ID", QString::number(_item->repliesPeerId().value), true);
	}

	addField(layout, "Views", QString::number(_item->viewsCount()));
	addField(layout, "Forwards", QString::number(_item->forwardsCount()));

	if (const auto author = _item->author()) {
		addField(layout, "Author ID", QString::number(author->id.value), true);
	}

	if (_item->groupId()) {
		addField(layout, "Group ID",
			QString::number(_item->groupId()), true);
	}

	addField(layout, "Pinned", _item->isPinned() ? "Yes" : "No");
	addField(layout, "Mentioned", _item->mentionsMe() ? "Yes" : "No");
	addField(layout, "Has Replies", _item->hasReplies() ? "Yes" : "No");

	if (_item->ttl() > 0) {
		addField(layout, "TTL (self-destruct)", QString::number(_item->ttl()) + "s");
	}

	if (const auto media = _item->media()) {
		if (const auto doc = media->document()) {
			addField(layout, "Document ID", QString::number(doc->id), true);
			addField(layout, "Document Access Hash", QString::number(doc->accessHash), true);
			addField(layout, "DC ID", QString::number(doc->dc));
			addField(layout, "File Size", QString::number(doc->size) + " bytes");
			addField(layout, "MIME Type", QString(doc->mimeString()));
		} else if (const auto photo = media->photo()) {
			addField(layout, "Photo ID", QString::number(photo->id), true);
			addField(layout, "Photo Access Hash", QString::number(photo->accessHash), true);
		}
	}

	if (_item->reactions().hasSenders()) {
		addField(layout, "Has Reactions", "Yes");
	}

	addField(layout, "Full ID",
		QString::number(peerId) + "_" + QString::number(msgId.bare), true);

	inner->setLayout(layout);

	auto height = layout->sizeHint().height();
	auto maxHeight = st::boxMaxHeight;
	auto h = std::min(height + st::boxPadding.bottom() * 2, maxHeight);
	setDimensions(st::boxWideWidth, h);
	scroll->resize(st::boxWideWidth, h);

	addButton(tr::lng_close(), [=] { closeBox(); });
}

} // namespace Plugins
