#undef NDEBUG
#include <cassert>
#include "../mac/Input.h"
#include "../src/MacroBackend.hpp"
#include "../src/Backend.hpp"
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QTemporaryDir>
#include <QThread>
#include <QDir>
#include <QTest>
#include <atomic>

static FlintCallback capture;
static std::atomic<int> presses=0;
static QList<int> played;
bool hasAccess(){return true;}
bool canListen(){return true;}
void requestAccess(bool){}
void releaseAll(){}
void unbindShortcut(int){}
bool bindShortcut(int,int,int,ShortcutCallback){return true;}
int flintKey(int k){return k;}
int macKey(int k){return k;}
void stopListening(){capture=nullptr;}
bool listenForInput(FlintCallback cb){capture=cb;return true;}
bool postInput(int kind,int key,bool down,int,int,int,bool){
    if (kind==ButtonEventKind && down) ++presses;
    if (kind==KeyEventKind && down) played.append(key);
    return true;
}
int main(int argc,char** argv){
    QTemporaryDir dir;
    assert(dir.isValid());
    qputenv("LOCALAPPDATA",dir.path().toUtf8());
    QGuiApplication app(argc,argv);
    Backend b;
    MacroBackend m(&b);
    QQmlApplicationEngine e;
    e.rootContext()->setContextProperty("backend",&b);
    e.rootContext()->setContextProperty("macro",&m);
    e.load(QUrl::fromLocalFile(QDir::current().absoluteFilePath("qml/Main.qml")));
    assert(!e.rootObjects().isEmpty());
    auto w=qobject_cast<QQuickWindow*>(e.rootObjects().first());
    assert(w);
    b.attachWindow(w); m.attachWindow(w); w->show();
    for (int i=0;i<2;++i) {
        w->setProperty("activeTab",i);
        QTest::qWait(250);
        assert(w->grabWindow().save(i ? "build/macro.png":"build/clicker.png"));
    }
    b.setRepeatForever(false); b.setRepeatCount(3); b.setIntervalMs(10); b.start();
    assert(QTest::qWaitFor([&]{return !b.running();},2000));
    assert(presses==3);
    m.startRecording(false);
    assert(capture);
    capture(MoveEventKind,0,false,10,20,0);
    m.stop();
    assert(m.steps().isEmpty());
    m.startRecording(true);
    capture(ButtonEventKind,1,true,10,10,0);
    capture(MoveEventKind,0,false,11,11,0);
    capture(MoveEventKind,0,false,17,20,0);
    capture(ButtonEventKind,1,false,17,20,0);
    m.stop();
    assert(!capture);
    auto steps=m.steps();
    int moves=0;
    for (const auto& v:steps) if(v.toMap()["type"]=="pointer") ++moves;
    assert(moves==2);
    auto file=QUrl::fromLocalFile(dir.filePath("test.flintmacro"));
    assert(m.save(file)); m.newMacro(); assert(m.open(file)); assert(m.steps().size()==steps.size());
    m.newMacro();
    auto step=m.defaultStep("press"); step["key"]="Ctrl+C";
    assert(m.putStep(-1,step));
    m.setLoops(1);
    for (bool convert:{false,true}) {
        m.setProperty("translateCtrl",convert);
        m.play();
        assert(QTest::qWaitFor([&]{return !m.busy();},2000));
        assert(played==QList<int>({convert?91:17,67})); played.clear();
    }
    m.newMacro();
    m.startRecording(true);
    for (int i=0;i<10000;++i) capture(MoveEventKind,0,false,i,10,0);
    m.stop();
    assert(m.steps().size()<100);
}
