// widgettest2.cpp
#include <QApplication>
#include <QWidget>
#include <QLineEdit>
#include <QToolButton>
#include <QGridLayout>
#include <QTimer>
#include <QFont>
#include <cstring>
#include <unistd.h>

static void say(const char *s) { write(2, s, strlen(s)); write(2, "\n", 1); }
static void step(const char *s)
{
    say(s);
    QCoreApplication::processEvents();
    say("   processEvents returned");
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "amiga");
    if (!qEnvironmentVariableIsSet("QT_QPA_FONTDIR"))
        qputenv("QT_QPA_FONTDIR", "/fonts/_TrueType");

    QApplication app(argc, argv);
    QWidget w;
    QGridLayout *grid = new QGridLayout(&w);

    QLineEdit *display = new QLineEdit("0");
    display->setReadOnly(true);
    display->setAlignment(Qt::AlignRight);
    display->setMaxLength(15);
    grid->addWidget(display, 0, 0, 1, 4);
    w.show();
    step("A: line edit shown");

    QFont f = display->font();
    f.setPointSize(f.pointSize() + 8);
    display->setFont(f);
    step("B: larger font on line edit");

    for (int i = 0; i < 16; ++i) {
        QToolButton *b = new QToolButton;
        b->setText(QString::number(i));
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        QFont bf = b->font();
        bf.setPointSize(bf.pointSize() + 8);
        b->setFont(bf);
        grid->addWidget(b, 1 + i / 4, i % 4);
    }
    step("C: 16 tool buttons with larger font");

    grid->setSizeConstraint(QLayout::SetFixedSize);
    step("D: SetFixedSize layout");          // my main suspect

    w.setWindowTitle("Calculator");
    step("E: window title set");

    QTimer::singleShot(3000, &app, []{ say("F: timer fired"); QCoreApplication::quit(); });
    say("G: entering exec()");
    int r = app.exec();
    say("H: exec returned");
    return r;
}