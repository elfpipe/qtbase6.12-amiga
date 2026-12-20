// coretest.cpp
#include <QCoreApplication>
#include <QTimer>
#include <cstdio>
#include <unistd.h>

static void say(const char *s) { write(2, s, strlen(s)); write(2, "\n", 1); }

int main(int argc, char **argv)
{
    say("1: main reached");
    QCoreApplication app(argc, argv);
    say("2: QCoreApplication constructed");

    QTimer::singleShot(0, &app, []{ say("3: zero timer fired"); });
    QTimer::singleShot(500, &app, []{ say("4: 500ms timer fired"); QCoreApplication::quit(); });

    say("5: entering exec()");
    int r = app.exec();
    say("6: exec returned");
    return r;
}