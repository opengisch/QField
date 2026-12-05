

# File qfexternalaccessorymodel.h

[**File List**](files.md) **>** [**core**](dir_aebb8dcc11953d78e620bbef0b9e2183.md) **>** [**positioning**](dir_a0fecca670957e90f44ebd037fd955ed.md) **>** [**qfexternalaccessorymodel.h**](qfexternalaccessorymodel_8h.md)

[Go to the documentation of this file](qfexternalaccessorymodel_8h.md)


```C++
/***************************************************************************
  qfexternalaccessorymodel.h - QfExternalAccessoryModel

 ---------------------
 begin                : November 2026
 copyright            : (C) 2026 by Mohsen Dehghanzadeh
 email                : mohsen@opengis.ch
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/

#ifndef QFEXTERNALACCESSORYMODEL_H
#define QFEXTERNALACCESSORYMODEL_H

#include <QAbstractListModel>

class QfExternalAccessoryModel : public QAbstractListModel
{
    Q_OBJECT

  public:
    enum Roles
    {
      AccessoryNameRole = Qt::UserRole + 1,
      AccessoryManufacturerRole,
      AccessoryModelNumberRole,
      AccessorySerialNumberRole,
      AccessoryProtocolsRole,
    };
    Q_ENUM( Roles )

    explicit QfExternalAccessoryModel( QObject *parent = nullptr );

    int rowCount( const QModelIndex &parent = QModelIndex() ) const override;

    QVariant data( const QModelIndex &index, int role = Qt::DisplayRole ) const override;

    QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE void refresh();

    Q_INVOKABLE int findIndexFromSerialNumber( const QString &serialNumber ) const;

  private:
    struct Accessory
    {
        QString name;
        QString manufacturer;
        QString modelNumber;
        QString serialNumber;
        QStringList protocols;
    };

    QList<Accessory> mAccessories;
};

#endif // QFEXTERNALACCESSORYMODEL_H
```


