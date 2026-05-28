#pragma once

#include "ui/boxes/box_content.h"
#include "history/history_item.h"

namespace Window {
class SessionController;
} // namespace Window

namespace Plugins {

class MessageDetailsBox final : public Ui::BoxContent {
public:
	MessageDetailsBox(
		QWidget*,
		not_null<HistoryItem*> item,
		not_null<Window::SessionController*> controller);

protected:
	void prepare() override;

private:
	void addField(
		not_null<QVBoxLayout*> layout,
		const QString &label,
		const QString &value,
		bool copyable = false);

	const not_null<HistoryItem*> _item;
	const not_null<Window::SessionController*> _controller;
};

} // namespace Plugins
