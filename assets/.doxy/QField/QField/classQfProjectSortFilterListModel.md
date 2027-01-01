

# Class QfProjectSortFilterListModel



[**ClassList**](annotated.md) **>** [**QfProjectSortFilterListModel**](classQfProjectSortFilterListModel.md)








Inherits the following classes: QSortFilterProxyModel


























## Public Properties

| Type | Name |
| ---: | :--- |
| property int | [**limit**](classQfProjectSortFilterListModel.md#property-limit-12)  <br> |
| property [**QfProjectListModel**](classQfProjectListModel.md) \* | [**projectListModel**](classQfProjectSortFilterListModel.md#property-projectlistmodel-12)  <br> |
| property bool | [**showOpenedOnly**](classQfProjectSortFilterListModel.md#property-showopenedonly-12)  <br> |




## Public Signals

| Type | Name |
| ---: | :--- |
| signal void | [**limitChanged**](classQfProjectSortFilterListModel.md#signal-limitchanged)  <br> |
| signal void | [**projectListModelChanged**](classQfProjectSortFilterListModel.md#signal-projectlistmodelchanged)  <br> |
| signal void | [**showOpenedOnlyChanged**](classQfProjectSortFilterListModel.md#signal-showopenedonlychanged)  <br> |




## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfProjectSortFilterListModel**](#function-qfprojectsortfilterlistmodel) (QObject \* parent=nullptr) <br> |
|  int | [**limit**](#function-limit-22) () const<br> |
|  [**QfProjectListModel**](classQfProjectListModel.md) \* | [**projectListModel**](#function-projectlistmodel-22) () const<br> |
|  Q\_INVOKABLE void | [**reloadModel**](#function-reloadmodel) () <br> |
|  int | [**rowCount**](#function-rowcount) (const QModelIndex & parent) override const<br> |
|  void | [**setLimit**](#function-setlimit) (int limit) <br> |
|  void | [**setProjectListModel**](#function-setprojectlistmodel) ([**QfProjectListModel**](classQfProjectListModel.md) \* projectListModel) <br> |
|  void | [**setShowOpenedOnly**](#function-setshowopenedonly) (bool showOpenedOnly) <br> |
|  bool | [**showOpenedOnly**](#function-showopenedonly-22) () const<br> |
























## Protected Functions

| Type | Name |
| ---: | :--- |
| virtual bool | [**filterAcceptsRow**](#function-filteracceptsrow) (int source\_row, const QModelIndex & source\_parent) override const<br> |
|  bool | [**lessThan**](#function-lessthan) (const QModelIndex & sourceLeft, const QModelIndex & sourceRight) override const<br> |




## Public Properties Documentation




### property limit [1/2]

```C++
int QfProjectSortFilterListModel::limit;
```




<hr>



### property projectListModel [1/2]

```C++
QfProjectListModel * QfProjectSortFilterListModel::projectListModel;
```




<hr>



### property showOpenedOnly [1/2]

```C++
bool QfProjectSortFilterListModel::showOpenedOnly;
```




<hr>
## Public Signals Documentation




### signal limitChanged 

```C++
void QfProjectSortFilterListModel::limitChanged;
```



Emitted when the limit property has changed. 


        

<hr>



### signal projectListModelChanged 

```C++
void QfProjectSortFilterListModel::projectListModelChanged;
```



Emitted when the project list model has changed. 


        

<hr>



### signal showOpenedOnlyChanged 

```C++
void QfProjectSortFilterListModel::showOpenedOnlyChanged;
```



Emitted when show opened only property has changed. 


        

<hr>
## Public Functions Documentation




### function QfProjectSortFilterListModel 

```C++
explicit QfProjectSortFilterListModel::QfProjectSortFilterListModel (
    QObject * parent=nullptr
) 
```




<hr>



### function limit [2/2]

```C++
int QfProjectSortFilterListModel::limit () const
```



Returns the limit of rows returned by the model. 


        

<hr>



### function projectListModel [2/2]

```C++
QfProjectListModel * QfProjectSortFilterListModel::projectListModel () const
```



Returns the project list model used to filter and sort from. 


        

<hr>



### function reloadModel 

```C++
Q_INVOKABLE void QfProjectSortFilterListModel::reloadModel () 
```



Reloads the model. 


        

<hr>



### function rowCount 

```C++
int QfProjectSortFilterListModel::rowCount (
    const QModelIndex & parent
) override const
```




<hr>



### function setLimit 

```C++
void QfProjectSortFilterListModel::setLimit (
    int limit
) 
```



Sets the limit of rows returned by the model. 


        

<hr>



### function setProjectListModel 

```C++
void QfProjectSortFilterListModel::setProjectListModel (
    QfProjectListModel * projectListModel
) 
```



Sets the project list model used to filter and sort from. 


        

<hr>



### function setShowOpenedOnly 

```C++
void QfProjectSortFilterListModel::setShowOpenedOnly (
    bool showOpenedOnly
) 
```



Sets whether projects that have not been opened yet will be filtered out of the list. 


        

<hr>



### function showOpenedOnly [2/2]

```C++
bool QfProjectSortFilterListModel::showOpenedOnly () const
```



Returns whether projects that have not been opened yet will be filtered out of the list. 


        

<hr>
## Protected Functions Documentation




### function filterAcceptsRow 

```C++
virtual bool QfProjectSortFilterListModel::filterAcceptsRow (
    int source_row,
    const QModelIndex & source_parent
) override const
```




<hr>



### function lessThan 

```C++
bool QfProjectSortFilterListModel::lessThan (
    const QModelIndex & sourceLeft,
    const QModelIndex & sourceRight
) override const
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/gui/qfprojectlistmodel.h`

