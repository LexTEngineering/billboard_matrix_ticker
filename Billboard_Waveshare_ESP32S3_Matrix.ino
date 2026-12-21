#include "src/application/App.h"
#include "src/SensorLib/src/SensorQMI8658.hpp"

App app;

void setup() {

    Serial.begin(115200);

    delay(200);

    app.begin();
}



void loop() {

    app.update();

}
