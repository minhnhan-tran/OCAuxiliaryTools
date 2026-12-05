#ifndef BGJOB_H
#define BGJOB_H

#include <QCoreApplication>
#include <QEvent>
#include <QObject>
#include <QRunnable>
#include <QThreadPool>
#include <functional>

// Small helpers to keep slow external commands (diskutil, ioreg, check scripts) off
// the GUI thread. Header-only and Qt 5.9 compatible (no Qt Concurrent, no
// QMetaObject::invokeMethod(functor), which needs Qt 5.10).
namespace Bg {

class FnEvent : public QEvent {
 public:
  explicit FnEvent(std::function<void()> f) : QEvent(type()), fn(std::move(f)) {}
  static QEvent::Type type() {
    static const int t = QEvent::registerEventType();
    return static_cast<QEvent::Type>(t);
  }
  std::function<void()> fn;
};

// Lives on the GUI thread for the whole run (never deleted), so a worker may
// always post to it; the functor then runs on the GUI thread.
class GuiCallback : public QObject {
 public:
  void post(std::function<void()> f) { QCoreApplication::postEvent(this, new FnEvent(std::move(f))); }

 protected:
  bool event(QEvent* e) override {
    if (e->type() == FnEvent::type()) {
      static_cast<FnEvent*>(e)->fn();
      return true;
    }
    return QObject::event(e);
  }
};

inline GuiCallback* gui() {
  static GuiCallback* g = new GuiCallback;  // first call is on the GUI thread (see run())
  return g;
}

class Job : public QRunnable {
 public:
  explicit Job(std::function<void()> f) : f_(std::move(f)) { setAutoDelete(true); }
  void run() override { f_(); }

 private:
  std::function<void()> f_;
};

// Call from the GUI thread.
inline void run(std::function<void()> work) {
  gui();
  QThreadPool::globalInstance()->start(new Job(std::move(work)));
}

// Call from a worker: runs `f` on the GUI thread.
inline void toGui(std::function<void()> f) { gui()->post(std::move(f)); }

}  // namespace Bg

#endif
