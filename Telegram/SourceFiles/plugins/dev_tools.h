#pragma once

#include <QtCore/QObject>
#include "history/history_item.h"

namespace Ui {
class PopupMenu;
} // namespace Ui

namespace Window {
class SessionController;
} // namespace Window

namespace Plugins {
namespace DevTools {

void AddContextMenuItems(
	not_null<Ui::PopupMenu*> menu,
	not_null<HistoryItem*> item,
	not_null<Window::SessionController*> controller);

void ShowDetails(
	not_null<HistoryItem*> item,
	not_null<Window::SessionController*> controller);

} // namespace DevTools
} // namespace Plugins
