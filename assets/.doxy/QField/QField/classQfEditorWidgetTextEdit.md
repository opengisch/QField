

# Class QfEditorWidgetTextEdit



[**ClassList**](annotated.md) **>** [**QfEditorWidgetTextEdit**](classQfEditorWidgetTextEdit.md)








Inherits the following classes: [QfEditorWidgetBase](classQfEditorWidgetBase.md)






































## Public Properties

| Type | Name |
| ---: | :--- |
| property bool | [**isEditable**](classQfEditorWidgetTextEdit.md#property-iseditable)  <br> |


## Public Properties inherited from QfEditorWidgetBase

See [QfEditorWidgetBase](classQfEditorWidgetBase.md)

| Type | Name |
| ---: | :--- |
| property bool | [**hasMenu**](classQfEditorWidgetBase.md#property-hasmenu)  <br> |
| property bool | [**isEmpty**](classQfEditorWidgetBase.md#property-isempty)  <br> |
| property bool | [**isLoaded**](classQfEditorWidgetBase.md#property-isloaded)  <br> |
| property bool | [**isNull**](classQfEditorWidgetBase.md#property-isnull)  <br> |
| property Menu | [**menu**](classQfEditorWidgetBase.md#property-menu)  <br> |








## Public Signals inherited from QfEditorWidgetBase

See [QfEditorWidgetBase](classQfEditorWidgetBase.md)

| Type | Name |
| ---: | :--- |
| signal void | [**requestBarcode**](classQfEditorWidgetBase.md#signal-requestbarcode) (var item) <br> |
| signal void | [**requestGeometry**](classQfEditorWidgetBase.md#signal-requestgeometry) (var item, var layer) <br> |
| signal void | [**requestJumpToPoint**](classQfEditorWidgetBase.md#signal-requestjumptopoint) (var center, real scale, bool handleMargins) <br> |
| signal void | [**valueChangeRequested**](classQfEditorWidgetBase.md#signal-valuechangerequested) (var value, bool isNull) <br> |






## Public Functions

| Type | Name |
| ---: | :--- |
|  void | [**commitValue**](#function-commitvalue) (text) <br> |
|  void | [**requestedBarcodeReceived**](#function-requestedbarcodereceived) (string) <br> |


## Public Functions inherited from QfEditorWidgetBase

See [QfEditorWidgetBase](classQfEditorWidgetBase.md)

| Type | Name |
| ---: | :--- |
|  void | [**parseNumberToLocaleString**](classQfEditorWidgetBase.md#function-parsenumbertolocalestring) (number, precision, omitGroupSeparator) <br> |
|  void | [**parseValueToNumber**](classQfEditorWidgetBase.md#function-parsevaluetonumber) (value) <br> |






















































## Public Properties Documentation




### property isEditable 

```C++
bool QfEditorWidgetTextEdit::isEditable;
```





**Remark:**

This property is read-only 





        

<hr>
## Public Functions Documentation




### function commitValue 

```C++
void QfEditorWidgetTextEdit::commitValue (
    text
) 
```




<hr>



### function requestedBarcodeReceived 

```C++
void QfEditorWidgetTextEdit::requestedBarcodeReceived (
    string
) 
```




<hr>

------------------------------
The documentation for this class was generated from the following file `src/gui/qml/editorwidgets/QfEditorWidgetTextEdit.qml`

