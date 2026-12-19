#pragma once

#include <QSaveFile>
#include <QStringList>
#include <QList>

namespace CsvExport {
inline QString field(QString value) {
    // Spreadsheet applications must treat user-controlled names as text.
    const QString trimmed = value.trimmed();
    if (!trimmed.isEmpty() && QStringLiteral("=+-@").contains(trimmed.at(0))) value.prepend(QLatin1Char('\''));
    value.replace(QStringLiteral("\""), QStringLiteral("\"\""));
    return QLatin1Char('"') + value + QLatin1Char('"');
}

inline bool write(const QString &path, const QList<QStringList> &rows, QString *error) {
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) { if (error) *error = file.errorString(); return false; }
    QByteArray data("\xEF\xBB\xBF");
    for (const QStringList &row : rows) {
        QStringList fields;
        for (const QString &value : row) fields << field(value);
        data += (fields.join(QLatin1Char(',')) + QStringLiteral("\r\n")).toUtf8();
    }
    if (file.write(data) != data.size()) { if (error) *error = file.errorString(); file.cancelWriting(); return false; }
    if (!file.commit()) { if (error) *error = file.errorString(); return false; }
    return true;
}
}
