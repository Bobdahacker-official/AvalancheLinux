#pragma once
#include <QtCore>
#include <QtDBus>
class Desks : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface","org.avalanche.Desks")
public:
    using QObject::QObject;
    QString mode, name;
    QDBusInterface scripts{"org.kde.KWin","/Scripting","org.kde.kwin.Scripting"};
    QTemporaryFile js;
    QTimer timeout;
    void unload() {
        timeout.stop();
        scripts.call("unloadScript","ridge-desks");
        mode.clear();
    }
    QString run(QString task, QString title, QByteArray data="[]") {
        auto bus=QDBusConnection::sessionBus();
        if (!scripts.isValid()) return "Open a Plasma Wayland session to use desks.";
        if (!bus.interface()->isServiceRegistered("org.avalanche.Desks").value()) {
            if (!bus.registerService("org.avalanche.Desks") ||
                !bus.registerObject("/Desks",this,QDBusConnection::ExportAllSlots))
                return "Cannot register the desk service.";
        } else if (!bus.objectRegisteredAt("/Desks")) return "Use the first open Ridge window.";
        unload();
        QFile src("/usr/share/avalanche/desks.js");
        if(!src.open(QFile::ReadOnly) || (!js.isOpen() && !js.open())) return "Cannot load desk script.";
        js.resize(0);
        js.seek(0);
        js.write("const operation='"+task.toUtf8()+"'; const saved="+data+";\n"+src.readAll());
        js.flush();
        name=title;
        mode=task;
        QDBusReply<int> id=scripts.call("loadScript",js.fileName(),"ridge-desks");
        if (!id.isValid() || id.value()<0) return "KWin could not load the desk script.";
        QDBusInterface script("org.kde.KWin","/Scripting/Script"+QString::number(id.value()),"org.kde.kwin.Script");
        script.asyncCall("run");
        timeout.setSingleShot(true);
        timeout.start(30000);
        return task=="save" ? "Capturing windows…" : "Restoring windows…";
    }
    ~Desks() override { if(!mode.isEmpty()) unload(); }
signals:
    void report(QString text);
public slots:
    void Captured(const QString &raw) {
        if(mode!="save") return;
        mode="saved";
        auto items=QJsonDocument::fromJson(raw.toUtf8()).array();
        if(items.isEmpty()){ emit report("No application windows on this desktop."); return; }
        QSettings().setValue("desks/"+name,QJsonDocument(items).toJson(QJsonDocument::Compact));
        emit report(QString("Saved %1 windows").arg(items.size()));
    }
    void Missing(const QString &raw) {
        if(mode!="restore") return;
        mode="waiting";
        QSet<QString> seen;
        for(auto v:QJsonDocument::fromJson(raw.toUtf8()).array()){
            const QString app=v.toString();
            if(!QRegularExpression("^[a-zA-Z0-9_][a-zA-Z0-9_.-]*$").match(app).hasMatch() || seen.contains(app)) continue;
            seen.insert(app);
            QProcess::startDetached("gtk-launch",{app});
        }
        emit report(QString("Repositioned open windows. Requested %1 apps.").arg(seen.size()));
    }
};
