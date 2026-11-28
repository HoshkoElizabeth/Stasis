#ifndef HOSTSFILE_H
#define HOSTSFILE_H

#include <QString>
#include <QStringList>

// Чисті функції для роботи з ТЕКСТОМ файлу hosts.
// Самі нічого не читають і не пишуть на диск, тому їх легко тестувати.
namespace HostsFile {

// Мітка, якою позначаємо наші рядки, щоб знайти й видалити лише їх
inline const QString kMarker = QStringLiteral("# Stasis");

// Прибирає всі рядки Stasis і додає нові блокування для доменів
QString applyBlock(const QString &content, const QStringList &domains);

// Прибирає всі рядки Stasis, решту файлу не чіпає
QString removeBlock(const QString &content);

// Чи є у файлі наші рядки (для аварійного розблокування при старті)
bool hasBlock(const QString &content);

} // namespace HostsFile

#endif // HOSTSFILE_H
