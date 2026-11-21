#pragma once

#include <QString>

class QWidget;

namespace Feedback {
enum class Kind { Information, Warning, Success };

void show(QWidget *parent, const QString &title, const QString &message,
          Kind kind = Kind::Information);
bool confirm(QWidget *parent, const QString &title, const QString &message);
}
