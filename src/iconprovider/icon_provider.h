#pragma once

#include <QDir>
#include <QObject>
#include <QPixmap>
#include <QQuickImageProvider>
#include <QSize>
#include <QString>

namespace ns::iconprovider {
class IconProvider : public QQuickImageProvider {
public:
  explicit IconProvider(const QString &path, QString name);

  QPixmap requestPixmap(const QString &id, QSize *size,
                        const QSize &requestedSize) override;

  QPixmap missingPixmap(const QSize &size);

private:
  const QDir    m_path;
  const QString m_name;

  QPixmap handleSystemIcon(const QString &name, QSize *size,
                           const QSize &resolvedSize);
  QPixmap handleShellIcon(const QString &name, QSize *size,
                          const QSize &resolvedSize);
};
} // namespace ns::iconprovider
