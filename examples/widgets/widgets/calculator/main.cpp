// Copyright (C) 2016 The Qt Company Ltd.
// SPDX-License-Identifier: LicenseRef-Qt-Commercial OR BSD-3-Clause

#include <QApplication>

#include "calculator.h"
#include <unistd.h>

static void say(const char *s) { write(2, s, strlen(s)); write(2, "\n", 1); }

int main(int argc, char **argv)
{

    qputenv("QT_QPA_PLATFORM", "amiga");
    if (!qEnvironmentVariableIsSet("QT_QPA_FONTDIR"))
        qputenv("QT_QPA_FONTDIR", "/fonts/_TrueType");

        say("1: main");
        QApplication app(argc, argv);
        say("2: app constructed");
        // Calculator calc;
        say("3: Calculator constructed");
        // calc.show();
        say("4: shown");
        return app.exec();
    // return 0;
    // QApplication app(argc, argv);
    // Calculator calc;
    // calc.show();
    // return app.exec();
}
