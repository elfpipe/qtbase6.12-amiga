// guitest.cpp
#include <QGuiApplication>
#include <QWindow>
#include <QTimer>
#include <cstring>
#include <unistd.h>

static void say(const char *s) { write(2, s, strlen(s)); write(2, "\n", 1); }

int main(int argc, char **argv)
{
    say("1: main reached");
    QGuiApplication app(argc, argv);
    say("2: QGuiApplication constructed (platform plugin loaded)");

    QWindow w;
    w.resize(320, 200);
    say("3: window created");
    w.show();
    say("4: window shown");

    QTimer::singleShot(3000, &app, []{ say("5: 3s timer fired"); QCoreApplication::quit(); });
    say("6: entering exec()");
    int r = app.exec();
    say("7: exec returned");
    return r;
}

// #include <QGuiApplication>
// #include <QRasterWindow>
// #include <QPainter>

// struct R : QRasterWindow {
// void paintEvent(QPaintEvent *) override {
//     QPainter p(this);
//     p.fillRect(QRect(0, 0, width(), height()), Qt::red);
//     p.setPen(Qt::white);
//     p.drawText(20, 40, "raster ok");
// }};
// int main(int c, char **v) { QGuiApplication a(c, v); R r; r.resize(320, 200); r.show(); return a.exec(); }
