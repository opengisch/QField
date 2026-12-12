

# Class QfExternalAccessoryModel



[**ClassList**](annotated.md) **>** [**QfExternalAccessoryModel**](classQfExternalAccessoryModel.md)



[More...](#detailed-description)

* `#include <qfexternalaccessorymodel.h>`



Inherits the following classes: QAbstractListModel














## Public Types

| Type | Name |
| ---: | :--- |
| enum  | [**Roles**](#enum-roles)  <br>_The roles provided by this model._  |




















## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfExternalAccessoryModel**](#function-qfexternalaccessorymodel) (QObject \* parent=nullptr) <br> |
|  QVariant | [**data**](#function-data) (const QModelIndex & index, int role=Qt::DisplayRole) override const<br> |
|  Q\_INVOKABLE int | [**findIndexFromSerialNumber**](#function-findindexfromserialnumber) (const QString & serialNumber) const<br> |
|  Q\_INVOKABLE void | [**refresh**](#function-refresh) () <br> |
|  QHash&lt; int, QByteArray &gt; | [**roleNames**](#function-rolenames) () override const<br> |
|  int | [**rowCount**](#function-rowcount) (const QModelIndex & parent=QModelIndex()) override const<br> |




























## Detailed Description


A model that provides the external accessories connected to an iOS device. 


    
## Public Types Documentation




### enum Roles 

_The roles provided by this model._ 
```C++
enum QfExternalAccessoryModel::Roles {
    AccessoryNameRole = Qt::UserRole + 1,
    AccessoryManufacturerRole,
    AccessoryModelNumberRole,
    AccessorySerialNumberRole,
    AccessoryProtocolsRole
};
```




<hr>
## Public Functions Documentation




### function QfExternalAccessoryModel 

```C++
explicit QfExternalAccessoryModel::QfExternalAccessoryModel (
    QObject * parent=nullptr
) 
```




<hr>



### function data 

```C++
QVariant QfExternalAccessoryModel::data (
    const QModelIndex & index,
    int role=Qt::DisplayRole
) override const
```




<hr>



### function findIndexFromSerialNumber 

```C++
Q_INVOKABLE int QfExternalAccessoryModel::findIndexFromSerialNumber (
    const QString & serialNumber
) const
```



Returns the row index for a given accessory _serialNumber_. 


        

<hr>



### function refresh 

```C++
Q_INVOKABLE void QfExternalAccessoryModel::refresh () 
```



Refresh the list of connected accessories. 


        

<hr>



### function roleNames 

```C++
QHash< int, QByteArray > QfExternalAccessoryModel::roleNames () override const
```




<hr>



### function rowCount 

```C++
int QfExternalAccessoryModel::rowCount (
    const QModelIndex & parent=QModelIndex()
) override const
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/core/positioning/qfexternalaccessorymodel.h`

