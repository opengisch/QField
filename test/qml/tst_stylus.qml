import QtQuick
import QtQuick.Controls
import QtTest
import org.qfield.core

Item {
  width: 400
  height: 400

  QfMapCanvas {
    id: mapCanvas
    anchors.fill: parent
  }

  Button {
    id: button
    width: 48
    height: 48
  }

  SignalSpy {
    id: buttonSpy
    target: button
    signalName: "clicked"
  }

  SignalSpy {
    id: mapCanvasSpy
    target: mapCanvas
    signalName: "clicked"
  }

  TestCase {
    name: "Stylus"
    when: windowShown

    function init() {
      buttonSpy.clear();
      mapCanvasSpy.clear();
    }

    function test_01_tapReachesButtonAboveMapCanvas() {
      stylus.tap(button);
      compare(buttonSpy.count, 1);
    }

    function test_02_tapReachesMapCanvas() {
      stylus.tap(mapCanvas);
      compare(mapCanvasSpy.count, 1);
      compare(buttonSpy.count, 0);
    }
  }
}
