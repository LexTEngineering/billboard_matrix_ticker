#include "src/application/App.h"

App app;

void setup() {

    delay(2000);

    Serial.begin(115200);

    delay(1500);

    app.begin();
}

void loop() {
    app.update();
}
