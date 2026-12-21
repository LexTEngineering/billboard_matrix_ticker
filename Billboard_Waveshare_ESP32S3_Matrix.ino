// Copyright (c) 2026 Lex Talkington @ LexTEngineering - Released under the MIT License
#include "src/application/App.h"

App app;

void setup() {

    Serial.begin(115200);

    delay(200);

    app.begin();
}


void loop() {

    app.update();

}
