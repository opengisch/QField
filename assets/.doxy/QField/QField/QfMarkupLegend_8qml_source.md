

# File QfMarkupLegend.qml

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qml**](dir_fe94622d8d68495e133d6eeeba479fc2.md) **>** [**QfMarkupLegend.qml**](QfMarkupLegend_8qml.md)

[Go to the documentation of this file](QfMarkupLegend_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Controls.Material.impl
import QtQuick.Layouts
import org.qgis
import org.qfield.core
import org.qfield.gui

ListView {
  id: markupLegend

  property bool isVisible: false
  property bool isInteractive: true
  property bool allowActiveCollectionChange: true
  property QfMarkupCollection activeCollection

  model: markupManager.collections
  flickableDirection: Flickable.VerticalFlick
  boundsBehavior: Flickable.StopAtBounds
  clip: true
  spacing: 0

  delegate: Rectangle {
    id: rectangle

    property QfMarkupCollection collection: modelData
    property string collectionName: modelData.name
    property string collectionUuid: modelData.uuid
    property bool isSelectedCollection: markupLegend.activeCollection == collection
    property bool isVisibleCollection: markupManager.hiddenCollectionUuids.indexOf(collectionUuid) === -1

    width: ListView.view.width
    height: Math.max(32, line.height) + 4
    color: isSelectedCollection ? QfTheme.mainColor : "transparent"
    radius: 2

    MouseArea {
      id: mouseArea
      anchors.fill: parent
      acceptedButtons: Qt.LeftButton | Qt.RightButton
      onClicked: mouse => {
        if (!markupLegend.isInteractive || !markupLegend.allowActiveCollectionChange) {
          return;
        }
        markupLegend.activeCollection = collection;
      }
      onDoubleClicked: {
        openProperties(collection);
      }
      onPressAndHold: {
        openProperties(collection);
      }
      onReleased: mouse => {
        if (mouse.button === Qt.RightButton) {
          pressAndHold(mouse);
        }
      }
    }

    Ripple {
      clip: true
      width: parent.width
      height: parent.height
      pressed: mouseArea.pressed
      anchor: parent
      active: mouseArea.pressed
      color: Material.rippleColor
    }

    Row {
      id: line
      anchors.verticalCenter: parent.verticalCenter
      leftPadding: 29
      spacing: 0

      Row {
        anchors.verticalCenter: parent.verticalCenter
        spacing: 5

        Item {
          id: collectionVisibility

          height: 24
          width: 24
          anchors.verticalCenter: parent.verticalCenter
          visible: true

          QfToolButton {
            height: 32
            width: height
            opacity: isVisibleCollection ? 1 : 0.25
            anchors.centerIn: parent
            iconSource: isVisibleCollection ? QfTheme.getThemeVectorIcon('ic_show_green_48dp') : QfTheme.getThemeVectorIcon('ic_hide_green_48dp')
            iconColor: isSelectedCollection ? QfTheme.mainOverlayColor : QfTheme.mainTextColor
            bgcolor: "transparent"
            enabled: markupLegend.isInteractive
            onClicked: {
              let hiddenCollectionUuids = markupManager.hiddenCollectionUuids;
              const idx = hiddenCollectionUuids.indexOf(collectionUuid);
              if (idx === -1) {
                hiddenCollectionUuids.push(collectionUuid);
              } else {
                hiddenCollectionUuids.splice(idx, 1);
              }
              markupManager.hiddenCollectionUuids = hiddenCollectionUuids;
              projectInfo.saveVisibleMarkupCollections();
            }
          }
        }

        Item {
          id: collectionIcon
          anchors.verticalCenter: parent.verticalCenter
          height: 24
          width: 24

          Image {
            anchors.fill: parent
            anchors.margins: 4
            fillMode: Image.PreserveAspectFit
            cache: false
            smooth: true
            mipmap: true
            source: QfTheme.getThemeVectorIcon('ic_markuplayer_18dp')
            opacity: isVisibleCollection ? 1 : 0.25
          }
        }

        Text {
          id: markupCollectionName
          width: rectangle.width - collectionVisibility.width - collectionIcon.width - line.leftPadding - 10
          padding: 3
          leftPadding: 0
          text: collectionName
          horizontalAlignment: Text.AlignLeft
          font: QfTheme.tipFont
          elide: Text.ElideRight
          opacity: isVisibleCollection ? 1 : 0.25
          color: {
            if (isSelectedCollection) {
              return QfTheme.mainOverlayColor;
            }
            return QfTheme.mainTextColor;
          }
        }
      }
    }
  }

  QfMarkupLegendItemProperties {
    id: itemProperties

    onRemoveMarkupCollection: {
      if (markupCollection) {
        if (markupCollection === activeCollection) {
          activeCollection = null;
        }

        markupManager.removeCollection(markupCollection.uuid);
        close();
      }
    }
  }

  function openProperties(collection) {
    itemProperties.markupCollection = collection;
    itemProperties.open();
  }
}
```


