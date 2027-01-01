

# File QfProjectCreationScreen.qml

[**File List**](files.md) **>** [**gui**](dir_99d0482cf009f9d97a0877749b817f19.md) **>** [**qml**](dir_fe94622d8d68495e133d6eeeba479fc2.md) **>** [**QfProjectCreationScreen.qml**](QfProjectCreationScreen_8qml.md)

[Go to the documentation of this file](QfProjectCreationScreen_8qml.md)


```C++
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Controls.Material.impl
import org.qfield.core
import org.qfield.gui

Page {
  id: projectCreation

  leftPadding: mainWindow.sceneLeftMargin
  rightPadding: mainWindow.sceneRightMargin

  signal triggerConnection
  signal triggerCloudify(string title, string path)
  signal triggerProjectLoad(string title, string path)

  header: QfPageHeader {
    title: qsTr("Create a new project")

    showBackButton: true
    showApplyButton: false
    showCancelButton: false
    showMenuButton: false

    topMargin: mainWindow.sceneTopMargin

    onBack: {
      projectCreation.visible = false;
    }
  }

  Flickable {
    id: contentFlickable
    anchors.fill: parent
    anchors.margins: 10
    contentHeight: newProjectConfigColumn.height + bottomRow.height + mainWindow.sceneBottomMargin + 50
    clip: true

    Column {
      id: newProjectConfigColumn
      width: parent.width
      spacing: 10

      Label {
        text: qsTr("This page will guide you through the creation of a simple project through simple configuration toggles. For more advanced needs, we advise you to create projects in QGIS using QFieldSync.")
        font: QfTheme.defaultFont
        color: QfTheme.mainTextColor
        wrapMode: Text.WordWrap
        width: parent.width
      }

      TextField {
        id: projectName
        width: parent.width
        height: 50
        font: QfTheme.defaultFont
        placeholderText: qsTr("New project name")
        text: ""
      }

      QfExpandableGroupBox {
        id: basemapExpandablePanel
        title: qsTr("Select your basemap")
        width: parent.width
        checked: true
        interactive: false
        icon: QfTheme.getThemeVectorIcon("ic_map_white_24dp")
        iconColor: QfTheme.mainTextColor

        content: Column {
          id: basemapColumn
          anchors.left: parent.left
          anchors.right: parent.right
          spacing: 10

          Label {
            text: qsTr("Choose a basemap for your project. Pick from the available options or provide your own custom URL.")
            font: QfTheme.defaultFont
            color: QfTheme.secondaryTextColor
            wrapMode: Text.WordWrap
            width: parent.width
          }

          Container {
            id: basemapProviders
            objectName: "basemapProviders"
            width: parent.width
            height: 95

            contentItem: ListView {
              width: parent.width
              height: parent.height
              model: parent.contentModel
              snapMode: ListView.SnapToItem
              orientation: ListView.Horizontal
              spacing: 4
            }

            QfProjectThumbnail {
              width: 150
              implicitHeight: 95
              radius: 4
              bgColor: QfTheme.groupBoxSurfaceColor
              previewImageSource: "qrc:/pictures/pictures/colorful.jpg"
              projectTitle.text: qsTr("Colorful")
              showType: false
              selected: basemapProviders.currentItem === this
              fillHeight: true
              showCustomizeIcon: false

              property Component settings: Component {
                Item {
                  property string name: "colorful"
                  property string customUrl: ""
                  property string customProvider: ""
                }
              }

              MouseArea {
                anchors.fill: parent
                onPressed: parent.isPressed = true
                onReleased: parent.isPressed = false
                onCanceled: parent.isPressed = false
                onClicked: {
                  Qt.inputMethod.hide();
                  basemapProviders.currentIndex = parent.ObjectModel.index;
                }
              }
            }
            QfProjectThumbnail {
              width: 150
              implicitHeight: 95
              radius: 4
              bgColor: QfTheme.groupBoxSurfaceColor
              previewImageSource: "qrc:/pictures/pictures/dark.jpg"
              projectTitle.text: qsTr("Darkgray")
              showType: false
              selected: basemapProviders.currentItem === this
              fillHeight: true
              showCustomizeIcon: false

              property Component settings: Component {
                Item {
                  property string name: "darkgray"
                  property string customUrl: ""
                  property string customProvider: ""
                }
              }

              MouseArea {
                anchors.fill: parent
                onPressed: parent.isPressed = true
                onReleased: parent.isPressed = false
                onCanceled: parent.isPressed = false
                onClicked: {
                  Qt.inputMethod.hide();
                  basemapProviders.currentIndex = parent.ObjectModel.index;
                }
              }
            }
            QfProjectThumbnail {
              width: 150
              implicitHeight: 95
              radius: 4
              bgColor: QfTheme.groupBoxSurfaceColor
              previewImageSource: "qrc:/pictures/pictures/lightgray.jpg"
              projectTitle.text: qsTr("Lightgray")
              showType: false
              selected: basemapProviders.currentItem === this
              fillHeight: true
              showCustomizeIcon: false

              property Component settings: Component {
                Item {
                  property string name: "lightgray"
                  property string customUrl: ""
                  property string customProvider: ""
                }
              }

              MouseArea {
                anchors.fill: parent
                onPressed: parent.isPressed = true
                onReleased: parent.isPressed = false
                onCanceled: parent.isPressed = false
                onClicked: {
                  Qt.inputMethod.hide();
                  basemapProviders.currentIndex = parent.ObjectModel.index;
                }
              }
            }
            QfProjectThumbnail {
              width: 150
              implicitHeight: 95
              radius: 4
              bgColor: "white"
              previewImageSource: ""
              projectTitle.text: qsTr("Blank")
              showType: false
              selected: basemapProviders.currentItem === this
              fillHeight: true
              showCustomizeIcon: false

              property Component settings: Component {
                Item {
                  property string name: "blank"
                  property string customSource: ""
                  property string customProvider: ""
                }
              }

              MouseArea {
                anchors.fill: parent
                onPressed: parent.isPressed = true
                onReleased: parent.isPressed = false
                onCanceled: parent.isPressed = false
                onClicked: {
                  Qt.inputMethod.hide();
                  basemapProviders.currentIndex = parent.ObjectModel.index;
                }
              }
            }
            QfProjectThumbnail {
              width: 150
              implicitHeight: 95
              radius: 4
              bgColor: QfTheme.groupBoxSurfaceColor
              previewImageSource: ""
              projectTitle.text: qsTr("Custom")
              showType: false
              selected: basemapProviders.currentItem === this
              fillHeight: true
              showCustomizeIcon: true

              property Component settings: Component {
                Column {
                  property string name: "custom"
                  property string customSource: ""
                  property string customProvider: ""

                  spacing: 4
                  width: parent.width
                  height: childrenRect.height

                  Label {
                    text: qsTr("Custom basemap URL")
                    font: QfTheme.defaultFont
                    color: QfTheme.mainTextColor
                    wrapMode: Text.WordWrap
                    width: parent.width
                  }

                  TextField {
                    id: basemapURL
                    font: QfTheme.defaultFont
                    placeholderText: text === "" && !focus ? "e.g., https://your-map-service.com/{z}/{x}/{y}.png" : ""
                    placeholderTextColor: QfTheme.secondaryTextColor
                    width: parent.width

                    onTextEdited: {
                      if (text !== "") {
                        if (text.indexOf("{z}") >= 0 || text.indexOf("{q}") >= 0) {
                          // XYZ raster layer URL
                          const params = {
                            "type": "xyz",
                            "url": text,
                            "zmin": 0,
                            "zmax": 19
                          };
                          customSource = QfUrlUtils.createEncodedUrl(params);
                          customProvider = "wms";
                          return;
                        } else if (text.indexOf(".json") >= 0 || text.indexOf("/style") >= 0) {
                          // Vector tile layer style URL
                          const params = {
                            "type": "xyz",
                            "styleUrl": text,
                            "zmin": 0,
                            "zmax": 14
                          };
                          customSource = QfUrlUtils.createEncodedUrl(params);
                          customProvider = "vectortile";
                          return;
                        }
                      }
                      customSource = "";
                      customProvider = "";
                    }
                  }
                }
              }

              MouseArea {
                anchors.fill: parent
                onPressed: parent.isPressed = true
                onReleased: parent.isPressed = false
                onCanceled: parent.isPressed = false
                onClicked: {
                  Qt.inputMethod.hide();
                  basemapProviders.currentIndex = parent.ObjectModel.index;
                }
              }
            }
          }

          Loader {
            id: basemapLoader
            width: parent.width
            sourceComponent: basemapProviders.currentItem ? basemapProviders.currentItem.settings : null
          }
        }
      }

      QfExpandableGroupBox {
        id: takeNotesGroupBox
        title: qsTr("Take notes?")
        width: parent.width
        checked: true
        icon: QfTheme.getThemeVectorIcon("ic_marker_white_24dp")
        iconColor: QfTheme.mainTextColor

        content: Column {
          id: takeNotesColumn
          anchors.left: parent.left
          anchors.right: parent.right
          spacing: 8

          Label {
            text: qsTr("Quickly capture notes with date, time, and comments. Optionally, attach multimedia items such as images and videos to enrich your notes.")
            font: QfTheme.defaultFont
            color: QfTheme.secondaryTextColor
            wrapMode: Text.WordWrap
            width: parent.width
          }

          RowLayout {
            width: parent.width
            spacing: 0

            CheckBox {
              id: takeMediaCheckBox
              Layout.alignment: Qt.AlignVCenter
              font: QfTheme.defaultFont
              indicator.height: 16
              indicator.width: 16
              indicator.implicitHeight: 24
              indicator.implicitWidth: 24
              implicitHeight: 32
              leftPadding: 1
              checked: true
            }

            Label {
              Layout.fillWidth: true
              Layout.alignment: Qt.AlignVCenter
              text: qsTr("Take image and video attachments")
              font: QfTheme.defaultFont
              color: QfTheme.mainTextColor
              wrapMode: Text.WordWrap

              MouseArea {
                anchors.fill: parent
                onClicked: {
                  takeMediaCheckBox.checked = !takeMediaCheckBox.checked;
                }
              }
            }
          }

          RowLayout {
            width: parent.width
            spacing: 0

            CheckBox {
              id: notesOnLinesPolygonsCheckBox
              font: QfTheme.defaultFont
              indicator.height: 16
              indicator.width: 16
              indicator.implicitHeight: 24
              indicator.implicitWidth: 24
              implicitHeight: 32
              leftPadding: 1
              checked: false
            }

            Label {
              Layout.fillWidth: true
              Layout.alignment: Qt.AlignVCenter
              text: qsTr("Allow notes on lines and polygons")
              font: QfTheme.defaultFont
              color: QfTheme.mainTextColor
              wrapMode: Text.WordWrap

              MouseArea {
                anchors.fill: parent
                onClicked: {
                  notesOnLinesPolygonsCheckBox.checked = !notesOnLinesPolygonsCheckBox.checked;
                }
              }
            }
          }
        }

        onClicked: {
          Qt.inputMethod.hide();
        }
      }

      QfExpandableGroupBox {
        id: trackPositionGroupBox
        title: qsTr("Track your position?")
        width: parent.width
        checked: false
        icon: QfTheme.getThemeVectorIcon("directions_walk_24dp")
        iconColor: QfTheme.mainTextColor

        content: Column {
          id: trackPositionColumn
          anchors.left: parent.left
          anchors.right: parent.right
          spacing: 8

          Label {
            text: qsTr("Record your location every second, along with date and time, to keep a precise track of your movements.")
            font: QfTheme.defaultFont
            color: QfTheme.secondaryTextColor
            wrapMode: Text.WordWrap
            width: parent.width
          }

          RowLayout {
            width: parent.width
            spacing: 0

            CheckBox {
              id: autoTrackPositionCheckBox
              font: QfTheme.defaultFont
              indicator.height: 16
              indicator.width: 16
              indicator.implicitHeight: 24
              indicator.implicitWidth: 24
              implicitHeight: 32
              leftPadding: 1
              checked: false
            }

            Label {
              Layout.fillWidth: true
              Layout.alignment: Qt.AlignVCenter
              text: qsTr("Begin tracking automatically")
              font: QfTheme.defaultFont
              color: QfTheme.mainTextColor
              wrapMode: Text.WordWrap

              MouseArea {
                anchors.fill: parent
                onClicked: {
                  autoTrackPositionCheckBox.checked = !autoTrackPositionCheckBox.checked;
                }
              }
            }
          }
        }

        onClicked: {
          Qt.inputMethod.hide();
        }
      }

      QfExpandableGroupBox {
        id: qfieldCloudGroupBox
        title: qsTr("Backup & collaborate?")
        width: parent.width
        checked: false
        icon: QfTheme.getThemeVectorIcon("ic_cloud_active_24dp")

        content: Column {
          id: databaseAndColabrationColumn
          anchors.left: parent.left
          anchors.right: parent.right
          spacing: 8

          Label {
            text: qsTr("QFieldCloud allows to synchronize and merge the data collected by your team in %1. From small individual projects to large data collection campaigns. ").arg(Qfield.name) + (Qt.platform.os !== "ios" ? "<a href=\"https://qfield.cloud/\">" + qsTr("Learn more about QFieldCloud here") + "</a>." : "")
            font: QfTheme.defaultFont
            color: QfTheme.secondaryTextColor
            wrapMode: Text.WordWrap
            width: parent.width
            textFormat: Text.RichText
            onLinkActivated: link => Qt.openUrlExternally(link)
          }

          RowLayout {
            width: parent.width
            spacing: 0

            CheckBox {
              id: autoPushCheckBox
              Layout.alignment: Qt.AlignVCenter
              font: QfTheme.defaultFont
              indicator.height: 16
              indicator.width: 16
              indicator.implicitHeight: 24
              indicator.implicitWidth: 24
              implicitHeight: 32
              leftPadding: 1
              checked: false
            }

            Label {
              Layout.fillWidth: true
              Layout.alignment: Qt.AlignVCenter
              text: qsTr("Automatically upload changes on a regular interval")
              font: QfTheme.defaultFont
              color: QfTheme.mainTextColor
              wrapMode: Text.WordWrap

              MouseArea {
                anchors.fill: parent
                onClicked: {
                  autoPushCheckBox.checked = !autoPushCheckBox.checked;
                }
              }
            }
          }
        }

        onClicked: {
          Qt.inputMethod.hide();
        }
      }
    }
  }

  Rectangle {
    id: bottomRow
    anchors.bottom: parent.bottom
    anchors.left: parent.left
    anchors.right: parent.right

    height: childrenRect.height + 20 + mainWindow.sceneBottomMargin
    color: QfTheme.darkTheme ? QfTheme.mainBackgroundColorSemiOpaque : QfTheme.lightestGraySemiOpaque

    QfButton {
      id: createProjectButton
      anchors.top: parent.top
      anchors.left: parent.left
      anchors.right: parent.right
      anchors.margins: 10
      bgcolor: QfTheme.mainColor

      text: qsTr("Create Project")

      onClicked: {
        if (projectName.text === "") {
          projectName.text = qsTr("My Project");
        }
        let projectConfig = {
          "title": projectName.text,
          "basemap": basemapLoader.item ? basemapLoader.item.name || "" : "colorful",
          "basemap_custom_source": basemapLoader.item ? basemapLoader.item.customSource || "" : "",
          "basemap_custom_provider": basemapLoader.item ? basemapLoader.item.customProvider || "" : "",
          "basemap_custom_extent": basemapLoader.item ? basemapLoader.item.customExtent || "" : "",
          "notes": takeNotesGroupBox.checked,
          "camera_capture": takeMediaCheckBox.checked,
          "notes_on_lines_polygons": notesOnLinesPolygonsCheckBox.checked,
          "tracks": trackPositionGroupBox.checked,
          "track_on_launch": autoTrackPositionCheckBox.checked,
          "auto_push_to_cloud": qfieldCloudGroupBox.checked && autoPushCheckBox.checked
        };
        if (qfieldCloudGroupBox.checked) {
          if (cloudConnection.status === QfCloudConnection.LoggedIn) {
            const projectFilePath = QfProjectUtils.createProject(projectConfig, positionSource.positionInformation);
            triggerCloudify(projectName.text, projectFilePath);
          } else {
            connection.enabled = true;
            triggerConnection();
          }
        } else {
          const projectFilePath = QfProjectUtils.createProject(projectConfig, positionSource.positionInformation);
          triggerProjectLoad(projectName.text, projectFilePath);
        }
      }
    }
  }

  Connections {
    id: connection
    target: cloudConnection
    enabled: false

    function onStatusChanged() {
      if (cloudConnection.status === QfCloudConnection.LoggedIn) {
        createProjectButton.click();
      }
    }
  }

  function show() {
    if (visible) {
      return;
    }
    projectName.text = "";
    contentFlickable.contentY = 0;
    visible = true;
  }

  onVisibleChanged: {
    connection.enabled = false;
  }

  Keys.onReleased: event => {
    if (event.key === Qt.Key_Back || event.key === Qt.Key_Escape) {
      event.accepted = true;
      header.onBack();
    }
  }
}
```


