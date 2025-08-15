import QtQuick 2.15
import QtQuick.Window 2.15
import QtLocation 5.15
import QtPositioning 5.15


Item {
    id: root
    visible: true
    width: 800
    height: 600
//    width: parent.width / 2 // Ширина равна ширине родителя
//    height: parent.height /2


    Plugin {
        id: mapPlugin
        name: "osm"

        // Вывода списка доступных плагинов:
        Component.onCompleted: {
            console.log("Available plugins:", availableServiceProviders)
        }

//        // Запрет на сетевые запросы
//        PluginParameter {
//            name: "osm.mapping.custom.host"
//            value: "invalid.host"
//        }

//        // Включаем оффлайн-режим
//        PluginParameter {
//            name: "osm.mapping.offline.mode"
//            value: true
//        }

//        // Указываем директорию с оффлайн-картами
//        PluginParameter {
//            name: "osm.mapping.offline.directory"
//            value: "/usr/local/perspectiva-test/offline_tiles"
//        }

//        // Настройки кэша (опционально)
//        PluginParameter {
//            name: "osm.mapping.cache.directory"
//            value: "/usr/local/perspectiva-test/cache"
//        }

    }


    Map {
        id: map
        anchors.fill: parent
        plugin: mapPlugin
        center: QtPositioning.coordinate(59.902848, 30.274626)
        zoomLevel: 10
    }


    Connections {
        target: maket

        // сигнал для добавления точки
         onAddMapPoint: {
             if (color === "blue") {
                 clearAllMarkers();
             }
             createMarker(latitude, longitude, color, delta);
         }
         // сигнал для очистки карты
         onCleanMapPoint: {
             clearAllMarkers();
         }
    }

    // Хранилище маркеров
     property var markers: []
     // f создания маркер
     function createMarker(lat, lon, color, delta) {
         console.log("Creating point at:", lat, lon, "color:", color, "delta:", delta);
         var pointSize = 14
         var coord = QtPositioning.coordinate(lat, lon);
         // Создаем точку
         var point = createComponentObj("point.qml", coord, pointSize, color)
         if (!point) return;
         // Создаем область если нужно
         var area = null;
         if (delta > 0) {
             area = createComponentObj("area.qml", coord, delta, color);
         }
         // Сохраняем маркер
          markers.push({"point": point, "area": area});
         // Центрирование для синей точки
         map.center = point.coordinate;
         map.zoomLevel = calculateOptimalZoom(Math.max(delta, pointSize));
     }
     // f создания компонента
     function createComponentObj(qml, coordinate, size, color) {
         var component = Qt.createComponent(qml);
         if (component.status === Component.Ready) {
             var obj = component.createObject(map, {
                 "coordinate": coordinate,
                 "sizeObj": size,
                 "colorObj": color
             });
             map.addMapItem(obj);
             return obj;
         } else {
             console.error(qml, "component error:", component.errorString());
             return null;
         }
     }
     // f расчета оптимального зума
     function calculateOptimalZoom(deltaMeters) {
         // Эмпирически подобранные константы для OSM
         const METERS_PER_PIXEL_AT_ZOOM0 = 156543.03392;
         const TILE_SIZE = 256;
         // Рассчитываем оптимальный зум
         var radiusPixels = Math.min(map.height, map.width) * 0.2; // Чтобы область занимала ~80% ширины
         var metersPerPixel = deltaMeters / radiusPixels;
         var zoom = Math.log2(METERS_PER_PIXEL_AT_ZOOM0 / metersPerPixel);
         // Ограничиваем минимальный и максимальный зум
         return Math.min(Math.max(zoom, 10), 18);
     }
     function clearAllMarkers() {
         for (var i = 0; i < markers.length; i++) {
             var marker = markers[i];
             if (marker.point) {
                 map.removeMapItem(marker.point);
                 marker.point.destroy();
             }
             if (marker.area) {
                 map.removeMapItem(marker.area);
                 marker.area.destroy();
             }
         }
         markers = [];
     }



    // обработчик клика по карте
//    signal pointClicked(double latitude, double longitude)

//    MouseArea {
//       anchors.fill: parent
//       drag.target: parent

//       onPressAndHold: {
//           if (!mouseArea.containsMouse) {
//               // Allow panning the map on long press (drag functionality)
//               drag.start();
//           }
//       }

////       onReleased: {
////       onClicked: {
////           // Получаем координаты точки, на которой был произведен клик
////             var coordinate = map.toCoordinate(Qt.point(mouse.x, mouse.y));
////             console.log("Click at:", coordinate.latitude, coordinate.longitude);
//////             root.pointClicked(coordinate.latitude, coordinate.longitude);

////             createMarker(coordinate.latitude, coordinate.longitude, "yellow");
////       }

////       onReleased: {
////           if (map.doubleClick) {
////               // Получаем координаты точки, на которой был произведен двойной клик
////               var coordinate = map.toCoordinate(Qt.point(mouse.x, mouse.y));
////               console.log("Double Click at:", coordinate.latitude, coordinate.longitude);

////               // Создаем маркер на точке двойного клика
////               createMarker(coordinate.latitude, coordinate.longitude, "yellow");
////           }
////       }
//   }


//    // f создания маркера
//    function createMarker(latitude, longitude, color) {
//        var component = Qt.createComponent("marker.qml");
//        if (component.status === Component.Ready) {
//            var marker = component.createObject(map, {
//                "coordinate": QtPositioning.coordinate(latitude, longitude),
//                "color": color
//            });
//            map.addMapItem(marker);
//        } else {
//            console.log("Failed to load marker component");
//        }
//    }


}

