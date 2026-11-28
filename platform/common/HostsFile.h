#ifndef HOSTSFILE_H
#define HOSTSFILE_H

#include <QString>
#include <QStringList>

// лише текст, без доступу до диска (зручно тестувати)
namespace HostsFile {

inline const QString kMarker = QStringLiteral("# Stasis");

QString applyBlock(const QString &content, const QStringList &domains);

QString removeBlock(const QString &content);

bool hasBlock(const QString &content);

} // namespace HostsFile

#endif // HOSTSFILE_H
