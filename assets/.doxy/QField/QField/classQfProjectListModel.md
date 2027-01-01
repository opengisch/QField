

# Class QfProjectListModel



[**ClassList**](annotated.md) **>** [**QfProjectListModel**](classQfProjectListModel.md)








Inherits the following classes: QAbstractListModel














## Public Types

| Type | Name |
| ---: | :--- |
| enum  | [**ProjectType**](#enum-projecttype)  <br> |
| enum  | [**Role**](#enum-role)  <br> |












## Public Properties

| Type | Name |
| ---: | :--- |
| property [**QfCloudProjectsModel**](classQfCloudProjectsModel.md) \* | [**cloudProjectsModel**](classQfProjectListModel.md#property-cloudprojectsmodel-12)  <br> |




## Public Signals

| Type | Name |
| ---: | :--- |
| signal void | [**cloudProjectsModelChanged**](classQfProjectListModel.md#signal-cloudprojectsmodelchanged)  <br> |




## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**QfProjectListModel**](#function-qfprojectlistmodel) (QObject \* parent=nullptr) <br> |
|  Q\_INVOKABLE void | [**addRecentProject**](#function-addrecentproject) (const QString & title, const QString & path) <br> |
|  [**QfCloudProjectsModel**](classQfCloudProjectsModel.md) \* | [**cloudProjectsModel**](#function-cloudprojectsmodel-22) () const<br> |
|  QVariant | [**data**](#function-data) (const QModelIndex & index, int role) override const<br> |
|  Q\_INVOKABLE void | [**reloadModel**](#function-reloadmodel) () <br> |
|  Q\_INVOKABLE void | [**removeRecentProject**](#function-removerecentproject) (const QString & path) <br> |
|  QHash&lt; int, QByteArray &gt; | [**roleNames**](#function-rolenames) () override const<br> |
|  int | [**rowCount**](#function-rowcount) (const QModelIndex & parent) override const<br> |
|  Q\_INVOKABLE void | [**saveProjectThumbnail**](#function-saveprojectthumbnail) (QgsProject \* project, [**QgsQuickMapCanvasMap**](classQgsQuickMapCanvasMap.md) \* mapCanvas) <br> |
|  void | [**setCloudProjectsModel**](#function-setcloudprojectsmodel) ([**QfCloudProjectsModel**](classQfCloudProjectsModel.md) \* cloudProjectsModel) <br> |




























## Public Types Documentation




### enum ProjectType 

```C++
enum QfProjectListModel::ProjectType {
    LocalProject,
    CloudProject,
    LocalDataset,
    LinkProject
};
```




<hr>



### enum Role 

```C++
enum QfProjectListModel::Role {
    ProjectTypeRole = Qt::UserRole,
    ProjectTitleRole,
    ProjectPathRole,
    ProjectThumbnailRole,
    ProjectLastOpenedRole,
    CloudProjectRole
};
```



Roles to get the data of the model. 


        

<hr>
## Public Properties Documentation




### property cloudProjectsModel [1/2]

```C++
QfCloudProjectsModel * QfProjectListModel::cloudProjectsModel;
```




<hr>
## Public Signals Documentation




### signal cloudProjectsModelChanged 

```C++
void QfProjectListModel::cloudProjectsModelChanged;
```



Emitted when the cloud projects model has changed. 


        

<hr>
## Public Functions Documentation




### function QfProjectListModel 

```C++
explicit QfProjectListModel::QfProjectListModel (
    QObject * parent=nullptr
) 
```




<hr>



### function addRecentProject 

```C++
Q_INVOKABLE void QfProjectListModel::addRecentProject (
    const QString & title,
    const QString & path
) 
```



Adds a project to the recent project list. 

**Parameters:**


* `title` the project title 
* `path` the project path 




        

<hr>



### function cloudProjectsModel [2/2]

```C++
QfCloudProjectsModel * QfProjectListModel::cloudProjectsModel () const
```



Returns the source cloud projects model from which the filtered list is derived. 


        

<hr>



### function data 

```C++
QVariant QfProjectListModel::data (
    const QModelIndex & index,
    int role
) override const
```




<hr>



### function reloadModel 

```C++
Q_INVOKABLE void QfProjectListModel::reloadModel () 
```



Reloads the model. 


        

<hr>



### function removeRecentProject 

```C++
Q_INVOKABLE void QfProjectListModel::removeRecentProject (
    const QString & path
) 
```



Removes a project from recent project list. 

**Parameters:**


* `path` the project path 




        

<hr>



### function roleNames 

```C++
QHash< int, QByteArray > QfProjectListModel::roleNames () override const
```




<hr>



### function rowCount 

```C++
int QfProjectListModel::rowCount (
    const QModelIndex & parent
) override const
```




<hr>



### function saveProjectThumbnail 

```C++
Q_INVOKABLE void QfProjectListModel::saveProjectThumbnail (
    QgsProject * project,
    QgsQuickMapCanvasMap * mapCanvas
) 
```




<hr>



### function setCloudProjectsModel 

```C++
void QfProjectListModel::setCloudProjectsModel (
    QfCloudProjectsModel * cloudProjectsModel
) 
```



Sets the source cloud projects model from which the filtered list is derived. 

**Parameters:**


* `projectsModel` the source cloud project model 




        

<hr>

------------------------------
The documentation for this class was generated from the following file `src/gui/qfprojectlistmodel.h`

