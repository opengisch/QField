

# File QfExternalAccessoryDeviceChooser.qml

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qml**](dir_fe94622d8d68495e133d6eeeba479fc2.md) **>** [**QfExternalAccessoryDeviceChooser.qml**](QfExternalAccessoryDeviceChooser_8qml.md)

[Go to the documentation of this file](QfExternalAccessoryDeviceChooser_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import org.qfield.core
import org.qfield.gui

Item {
  width: parent.width
  height: childrenRect.height

  property string deviceName: ''
  property string deviceAddress: ''

  function generateName() {
    return deviceName;
  }

  function setSettings(settings) {
    deviceName = settings['name'];
    deviceAddress = settings['address'];
  }

  function getSettings() {
    return {
      "name": deviceName,
      "address": deviceAddress
    };
  }

  Component.onCompleted: {
    externalAccessoryModel.refresh();
  }

  ColumnLayout {
    width: parent.width
    spacing: 5

    Label {
      Layout.fillWidth: true
      text: externalAccessoryComboBox.count > 0 ? qsTr("Select the accessory from the list below:") : qsTr("No accessories detected, refresh the list once a receiver is connected.")
      font: QfTheme.defaultFont

      wrapMode: Text.WordWrap
    }

    QfComboBox {
      id: externalAccessoryComboBox
      Layout.fillWidth: true
      visible: externalAccessoryComboBox.count > 0
      font: QfTheme.defaultFont

      popup.font: QfTheme.defaultFont
      popup.topMargin: mainWindow.sceneTopMargin
      popup.bottomMargin: mainWindow.sceneTopMargin

      textRole: 'display'
      model: QfExternalAccessoryModel {
        id: externalAccessoryModel
      }

      onCurrentIndexChanged: {
        if (currentIndex < 0) {
          deviceName = '';
          deviceAddress = '';
          return;
        }
        const modelIndex = externalAccessoryModel.index(currentIndex, 0);
        deviceName = externalAccessoryModel.data(modelIndex, QfExternalAccessoryModel.AccessoryNameRole);
        deviceAddress = externalAccessoryModel.data(modelIndex, QfExternalAccessoryModel.AccessorySerialNumberRole);
      }
    }

    QfButton {
      id: refreshButton
      Layout.fillWidth: true
      text: qsTr('Refresh list')

      onClicked: {
        externalAccessoryModel.refresh();
      }
    }

    Label {
      id: externalAccessoryName
      Layout.fillWidth: true
      Layout.leftMargin: 10
      visible: deviceAddress != ''
      font: QfTheme.defaultFont
      color: QfTheme.secondaryTextColor
      text: qsTr('Accessory name:') + '\n ' + deviceName
      wrapMode: Text.WordWrap
    }

    Label {
      id: externalAccessorySerialNumber
      Layout.fillWidth: true
      Layout.leftMargin: 10
      visible: deviceAddress != ''
      font: QfTheme.defaultFont
      color: QfTheme.secondaryTextColor
      text: qsTr('Accessory serial number:') + '\n ' + deviceAddress
      wrapMode: Text.WordWrap
    }
  }
}
```


