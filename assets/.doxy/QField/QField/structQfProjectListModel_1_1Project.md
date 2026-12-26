

# Struct QfProjectListModel::Project



[**ClassList**](annotated.md) **>** [**Project**](structQfProjectListModel_1_1Project.md)


























## Public Attributes

| Type | Name |
| ---: | :--- |
|  QDateTime | [**lastOpened**](#variable-lastopened)  <br> |
|  QString | [**path**](#variable-path)  <br> |
|  QString | [**thumbnail**](#variable-thumbnail)  <br> |
|  QString | [**title**](#variable-title)  <br> |
|  ProjectType | [**type**](#variable-type)   = `ProjectType::LocalProject`<br> |
|  QString | [**uniqueTitle**](#variable-uniquetitle)  <br> |
















## Public Functions

| Type | Name |
| ---: | :--- |
|   | [**Project**](#function-project) (ProjectType type=ProjectType::LocalProject, const QString & title=QString(), const QString & path=QString(), const QString & thumbnail=QString(), const QDateTime & lastOpened=QDateTime()) <br> |




























## Public Attributes Documentation




### variable lastOpened 

```C++
QDateTime QfProjectListModel::Project::lastOpened;
```




<hr>



### variable path 

```C++
QString QfProjectListModel::Project::path;
```




<hr>



### variable thumbnail 

```C++
QString QfProjectListModel::Project::thumbnail;
```




<hr>



### variable title 

```C++
QString QfProjectListModel::Project::title;
```




<hr>



### variable type 

```C++
ProjectType QfProjectListModel::Project::type;
```




<hr>



### variable uniqueTitle 

```C++
QString QfProjectListModel::Project::uniqueTitle;
```




<hr>
## Public Functions Documentation




### function Project 

```C++
inline Project::Project (
    ProjectType type=ProjectType::LocalProject,
    const QString & title=QString(),
    const QString & path=QString(),
    const QString & thumbnail=QString(),
    const QDateTime & lastOpened=QDateTime()
) 
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/gui/qfprojectlistmodel.h`

