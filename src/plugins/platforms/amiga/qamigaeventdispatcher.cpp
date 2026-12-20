#include "qamigaeventdispatcher.h"

using namespace std::chrono;
using namespace std::chrono_literals;

bool QAmigaEventDispatcher::processEvents(QEventLoop::ProcessEventsFlags flags)
{
    Q_D(QEventDispatcherUNIX);
    d->interrupt.storeRelaxed(0);

    // we are awake, broadcast it
    emit awake();

    auto threadData = d->threadData.loadRelaxed();
    QCoreApplicationPrivate::sendPostedEvents(nullptr, 0, threadData);

    const bool include_timers = (flags & QEventLoop::X11ExcludeTimers) == 0;
    const bool include_notifiers = (flags & QEventLoop::ExcludeSocketNotifiers) == 0;
    const bool wait_for_events = (flags & QEventLoop::WaitForMoreEvents) != 0;

    const bool canWait = (threadData->canWaitLocked()
                        && !d->interrupt.loadRelaxed()
                        && wait_for_events);

    if (canWait)
        emit aboutToBlock();

    if (d->interrupt.loadRelaxed())
        return false;

    QDeadlineTimer deadline;
    if (canWait) {
        if (include_timers) {
            std::optional<nanoseconds> remaining = d->timerList.timerWait();
            deadline = remaining ? QDeadlineTimer{*remaining}
                             : QDeadlineTimer(QDeadlineTimer::Forever);
        } else {
            deadline = QDeadlineTimer(QDeadlineTimer::Forever);
        }
    } else {
        // Using the default-constructed `deadline`, which is already expired,
        // ensures the code in the do-while loop in qt_safe_poll runs at least once.
    }

    unsigned int listenSignals = 0;
    listenSignals |= 1 << d->wakeupSignal;

    struct MsgPort *intuitionPort = QAmigaIntegration::messagePort();
    if (intuitionPort) {
        listenSignals |= 1 << intuitionPort->mp_SigBit;
    }

    d->pollfds.clear();
    d->pollfds.reserve(include_notifiers ? d->socketNotifiers.size() : 0);

    if (include_notifiers)
        for (auto it = d->socketNotifiers.cbegin(); it != d->socketNotifiers.cend(); ++it)
            d->pollfds.append(qt_make_pollfd(it.key(), it.value().events()));

    int nevents = 0;

    switch (qt_safe_poll(d->pollfds.data(), d->pollfds.size(), deadline, &listenSignals)) {
    case -1:
        qErrnoWarning("qt_safe_poll");
        if (QT_CONFIG(poll_exit_on_error))
            abort();
        break;
    case 0:
        break;
    default:
        if (include_notifiers)
            nevents += d->activateSocketNotifiers();
        break;
    }

    if (include_timers)
        nevents += d->activateTimers();

    if (intuitionPort) {
        while (struct IntuiMessage *msg = (struct IntuiMessage *)IExec->GetMsg(intuitionPort)) {
            struct IntuiMessage msgCopy = *msg;
            nevents++;
            bool replied = false;
            if (msgCopy.Class == IDCMP_NEWSIZE || msgCopy.Class == IDCMP_CHANGEWINDOW) {
                IExec->ReplyMsg((struct Message *)msg);
                replied = true;
            }

            QAmigaWindow *target = nullptr;
            for (int i = 0; i < windows.size(); i++) {
                if (windows.at(i)->intuitionWindow() == msgCopy.IDCMPWindow) {
                    target = windows.at(i);
                    break;
                }
            }

            if (target)
                target->processIntuiMessage(&msgCopy);

            if (!replied)
                IExec->ReplyMsg((struct Message *)msg);
        }
    }

    return QWindowSystemInterface::sendWindowSystemEvents(flags) || nevents > 0;
}