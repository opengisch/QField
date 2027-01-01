

# File QfEditorWidgetBase.qml

[**File List**](files.md) **>** [**editorwidgets**](dir_aa4aab3cdee284f0e217d9df55b13787.md) **>** [**QfEditorWidgetBase.qml**](QfEditorWidgetBase_8qml.md)

[Go to the documentation of this file](QfEditorWidgetBase_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import org.qfield.core
import org.qfield.gui

Item {
  property bool isLoaded: false
  property bool hasMenu: false
  readonly property bool isNull: QfFeatureUtils.attributeIsNull(value)
  readonly property bool isEmpty: value === ''

  property Menu menu: QfMenu {
    id: itemMenu
    title: qsTr("Item Menu")
    z: 10000 // 1000s are embedded feature forms, use a higher value to insure feature form popups always show above embedded feature formes

    topMargin: mainWindow.sceneTopMargin
    bottomMargin: mainWindow.sceneBottomMargin
  }

  signal valueChangeRequested(var value, bool isNull)

  signal requestGeometry(var item, var layer)

  signal requestBarcode(var item)

  signal requestJumpToPoint(var center, real scale, bool handleMargins)

  function parseValueToNumber(value) {
    if (typeof value === "number") {
      return value;
    }

    let parsedValue = 0;
    try {
      parsedValue = Number.fromLocaleString(Qt.locale(), value);
    } catch (error) {
      parsedValue = parseFloat(value);
    }

    return parsedValue;
  }

  function parseNumberToLocaleString(number, precision, omitGroupSeparator) {
    const parsedNumber = parseFloat(number);
    if (isNaN(parsedNumber)) {
      return '';
    }

    const numberParts = parsedNumber.toString().split("e");
    const mantissaParts = numberParts[0].split(".");
    const mantissaPrecision = mantissaParts.length > 1 ? mantissaParts[1].length : 0;
    const numberPrecision = Math.max(0, mantissaPrecision - (numberParts.length > 1 ? parseInt(numberParts[1]) : 0));
    let loc = Qt.locale();
    if (omitGroupSeparator) {
      loc.numberOptions = Locale.OmitGroupSeparator;
    }
    return Number(parsedNumber).toLocaleString(loc, 'f', precision > -1 ? precision : numberPrecision);
  }
}
```


