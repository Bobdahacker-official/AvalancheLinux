#include "horizon.h"
#include <QtWidgets>
#include "desks.h"
#include "captions.h"

static QString home(){ return QDir::homePath(); }
static QString data(){ return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation); }
static QString apps(){ return data()+"/applications"; }
static void info(QString s){ QMessageBox::information(nullptr,"Avalanche",s); }
static bool confirm(QString s){return QMessageBox::question(nullptr,"Avalanche",s)==QMessageBox::Yes;}
static void launch(QString program,QStringList args={}){
    if(!QProcess::startDetached(program,args)) info("Cannot open "+program);
}
static void terminal(QStringList args){
    launch("konsole",QStringList{"--hold","-e"}+args);
}
static QString nameFor(QString title){
    QString name=QInputDialog::getText(nullptr,title,"Name").trimmed();
    if(name.isEmpty()) return {};
    if(!QRegularExpression("^[\\p{L}0-9 _.-]{1,64}$").match(name).hasMatch()||name=="."||name==".."){
        info("Use letters, numbers, spaces, dots or dashes."); return {};
    }
    return name;
}
static QString read(QString path){
    QFile f(path);
    return f.open(QIODevice::ReadOnly)?QString::fromUtf8(f.readAll()).trimmed():QString();
}
static QString idFor(QString text){
    return QCryptographicHash::hash(text.toUtf8(),QCryptographicHash::Sha256).toHex().left(20);
}
static void pin(QString id,QString label,QString icon,QString mode){
    QDir().mkpath(apps());
    QSaveFile out(apps()+"/ridge-"+id+".desktop");
    if(!out.open(QIODevice::WriteOnly)){info(out.errorString());return;}
    out.write(QString("[Desktop Entry]\nType=Application\nName=%1\nIcon=%2\nExec=/usr/local/bin/ridge-desktop %3 %4\nCategories=Utility;\n")
              .arg(label,icon,mode,id).toUtf8());
    if(!out.commit()){ info(out.errorString()); return; }
    launch("kbuildsycoca6",{"--noincremental"});
}
static bool validSite(const QUrl &url){
    return url.isValid() && url.scheme()=="https" && !url.host().isEmpty() && url.userInfo().isEmpty();
}
static void openSite(QString id) {
    auto url=QSettings().value("sites/"+id+"/url").toUrl();
    if(!validSite(url)){ info("This website is no longer available."); return; }
    auto profile=data()+"/avalanche/web/"+id;
    QDir().mkpath(profile);
    QFile prefs(profile+"/user.js");
    if(prefs.open(QIODevice::WriteOnly)){
        prefs.write("user_pref(\"browser.shell.checkDefaultBrowser\", false);\n"
                    "user_pref(\"browser.startup.homepage_override.mstone\", \"ignore\");\n"
                    "user_pref(\"browser.aboutwelcome.enabled\", false);\n");
    }
    launch("firefox-esr",{"--no-remote","--profile",profile,"--name","ridge-"+id,"--new-window",url.toString()});
}
static QStringList gpuIds(){
    QStringList ids;
    QDir drm("/sys/class/drm");
    for(auto node:drm.entryList({"renderD*"},QDir::Dirs)){
        QString slot=QFileInfo(drm.filePath(node+"/device")).canonicalFilePath().section('/',-1);
        if(QRegularExpression("^[0-9a-f]{4}:[0-9a-f]{2}:[0-9a-f]{2}\\.[0-7]$").match(slot).hasMatch())
            ids<<slot;
    }
    return ids;
}
static QString gpuLabel(QString slot){
    auto path="/sys/bus/pci/devices/"+slot+"/";
    auto vendor=read(path+"vendor");
    auto brand=QMap<QString,QString>{{"0x10de","NVIDIA"},{"0x1002","AMD"},{"0x8086","Intel"}}.value(vendor,vendor);
    return brand+"  "+read(path+"device")+" / "+QFileInfo(path+"driver").canonicalFilePath().section('/',-1)+" / "+slot;
}
static void startProfile(QString id){
    QSettings s;
    s.beginGroup("profiles/"+id);
    QString app=s.value("program").toString(),gpu=s.value("gpu").toString();
    if(!QFileInfo(app).isExecutable() || !QFileInfo(app).isFile()){info("Select an installed executable.");return;}
    QProcess process;
    auto env=QProcessEnvironment::systemEnvironment();
    if(!gpu.isEmpty()){
        if(!gpuIds().contains(gpu)){info("The selected GPU is disconnected.");return;}
        env.insert("DRI_PRIME","pci-"+gpu.replace(':','_').replace('.','_'));
    }
    QStringList args=QProcess::splitCommand(s.value("args").toString());
    process.setWorkingDirectory(QFileInfo(app).absolutePath());
    if(s.value("game").toBool()){
        args=QStringList{"-f","-r",s.value("fps").toString(),"--",app}+args;
        app="gamescope";
    }
    process.setProcessEnvironment(env);
    process.setProgram(app);
    process.setArguments(args);
    if(!process.startDetached()) info("Could not start "+app);
}

static QFileInfoList oldDownloads(int days){
    QDir d(QStandardPaths::writableLocation(QStandardPaths::DownloadLocation));
    QFileInfoList files;
    if(d.path()=="." || d.canonicalPath()==QDir::home().canonicalPath() || days<30) return files;
    for(auto f:d.entryInfoList(QDir::Files|QDir::NoSymLinks,QDir::Size)){
        if(f.lastModified().daysTo(QDateTime::currentDateTime())<days ||
           QStringList{"part","crdownload","download"}.contains(f.suffix())) continue;
        files<<f;
    }
    return files;
}

class StudioList final : public QListWidget {
    QString empty;
public:
    explicit StudioList(const QString &message):empty(message){}
    void paintEvent(QPaintEvent *event) override {
        QListWidget::paintEvent(event);
        if(count()) return;
        QPainter p(viewport());
        p.setPen(QColor("#bcbcc6"));
        p.drawText(viewport()->rect().adjusted(12,6,-12,-6),Qt::AlignCenter|Qt::TextWordWrap,empty);
    }
};

class Studio final: public QWidget {
    QListWidget *nav=new QListWidget;
    QStackedWidget *panes=new QStackedWidget;
    QVBoxLayout *page=nullptr;
    Desks desks;
    QLabel *status=new QLabel;
    QListWidget *layouts=new StudioList("Save this desk to keep your window layout here.");
    QComboBox *gpu=new QComboBox;
    QComboBox *fps=new QComboBox;
    QCheckBox *game=new QCheckBox("Fullscreen through Gamescope");
    QLineEdit *exe=new QLineEdit;
    QLineEdit *args=new QLineEdit;
    QListWidget *sites=new StudioList("Install a website to add it to this list and Plasma.");
    QListWidget *shelf=new StudioList("Choose Pin files to build your shelf.");
    QPointer<Captions> captions;

    void section(QString name,QString icon,QString title,QString summary){
        auto entry=new QListWidgetItem(horizonIcon(icon,22),name);
        entry->setData(Qt::UserRole,summary);
        entry->setData(Qt::AccessibleDescriptionRole,summary);
        entry->setToolTip(title);
        nav->addItem(entry);
        auto scroll=new QScrollArea;
        scroll->setWidgetResizable(true);
        auto view=new QWidget;
        view->setObjectName("page");
        scroll->setWidget(view);
        panes->addWidget(scroll);
        page=new QVBoxLayout(view);
        page->setContentsMargins(30,26,30,24);
        page->setSpacing(11);
        auto heading=new QLabel(title);
        heading->setObjectName("heading");
        heading->setWordWrap(true);
        page->addWidget(heading);
    }
    void groupTitle(QString name){
        auto title=new QLabel(name);
        title->setObjectName("subhead");
        page->addWidget(title);
    }
    void text(QString s){
        auto l=new QLabel(s);
        l->setObjectName("detail");
        l->setWordWrap(true);
        page->addWidget(l);
    }
    template<class Func> void action(QString name,QString icon,Func fn){
        auto last=page->itemAt(page->count()-1);
        auto group=last?qobject_cast<QHBoxLayout*>(last->layout()):nullptr;
        if(!group || group->objectName()=="fields" || group->count()>=3){
            group=new QHBoxLayout;
            page->addLayout(group);
        }
        auto b=new QToolButton;
        b->setIcon(horizonIcon(icon,18));
        b->setIconSize(QSize(18,18));
        b->setText(name);
        b->setProperty("primary",icon=="document-save" || icon=="media-playback-start" || icon=="list-add" || icon=="kdeconnect" || icon=="edit-find");
        b->setProperty("danger",icon=="edit-delete" || icon=="list-remove" || icon=="user-trash");
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        group->addWidget(b,1);
        connect(b,&QToolButton::clicked,this,fn);
    }
    void refreshDesks(){
        QSettings settings;
        settings.beginGroup("desks");
        layouts->clear();
        layouts->addItems(settings.childKeys());
    }
    void restore(QString name){
        auto saved=QSettings().value("desks/"+name).toByteArray();
        if(saved.isEmpty()) return;
        status->setText(desks.run("restore",name,saved));
    }
    void deskPage(){
        section("Desks","preferences-desktop-virtual","Saved layouts","Windows & tiling");
        text("Save your documents before you switch desks. Restoring a layout moves open windows back into place and starts any missing apps.");
        page->addWidget(layouts);
        action("Save this desk","document-save",[this]{
            auto name=nameFor("Save desk");
            if(name.isEmpty()) return;
            if(QSettings().contains("desks/"+name) && !confirm("Replace this desk?")) return;
            status->setText(desks.run("save",name));
        });
        action("Restore desk","view-restore",[this]{if(auto item=layouts->currentItem()) restore(item->text());});
        action("Forget layout","edit-delete",[this]{
            if(auto item=layouts->currentItem()){
                QSettings().remove("desks/"+item->text());
                refreshDesks();
            }
        });
        page->addWidget(status);
        text("Meta + Shift + T   Toggle automatic tiling here\nMeta + Shift + F   Float or tile the focused window");
        connect(&desks,&Desks::report,this,[this](QString msg){status->setText(msg); refreshDesks();});
        connect(&desks.timeout,&QTimer::timeout,this,[this]{desks.unload();});
        refreshDesks();
    }
    void graphics(){
        section("Graphics","video-display","Graphics profiles","GPU & games");
        groupTitle("Render device");
        gpu->addItem("System default",QString());
        for(auto slot:gpuIds()) gpu->addItem(gpuLabel(slot),slot);
        page->addWidget(gpu);
        groupTitle("Application");
        exe->setPlaceholderText("Program path");
        auto program=new QHBoxLayout;
        program->addWidget(exe,1);
        page->addLayout(program);
        action("Select executable","document-open",[this]{
            auto file=QFileDialog::getOpenFileName(this,"Program","/usr/bin");
            if(!file.isEmpty()) exe->setText(file);
        });
        args->setPlaceholderText("Arguments, e.g. --new-window");
        page->addWidget(args);
        groupTitle("Game session");
        page->addWidget(game);
        fps->addItems({"60","90","120","144","30"});
        fps->setEnabled(false);
        connect(game,&QCheckBox::toggled,fps,&QWidget::setEnabled);
        auto limit=new QHBoxLayout;
        limit->addWidget(new QLabel("Frame rate (fps)"));
        limit->addWidget(fps,1);
        limit->setObjectName("fields");
        page->addLayout(limit);
        action("Save to Plasma and launch","media-playback-start",[this]{
            if(!QFileInfo(exe->text()).isExecutable() || !QFileInfo(exe->text()).isFile()){info("Choose a program first.");return;}
            auto name=nameFor("Launcher name");
            if(name.isEmpty()) return;
            auto id=idFor("gpu/"+name);
            QSettings s;
            s.beginGroup("profiles/"+id);
            s.setValue("program",exe->text());
            s.setValue("args",args->text());
            s.setValue("gpu",gpu->currentData());
            s.setValue("game",game->isChecked());
            s.setValue("fps",fps->currentText());
            s.sync();
            pin(id,name,"applications-games","--profile");
            startProfile(id);
        });
        action("Steam Big Picture","applications-games",[]{terminal({"/usr/local/libexec/ridge-couch"});});
        page->addStretch();
    }
    void web(){
        section("Web apps","internet-web-browser","Web applications","Firefox profiles");
        text("Each launcher opens a separate Firefox ESR profile with its own logins, permissions and storage.");
        page->addWidget(sites);
        auto reload=[this]{
            sites->clear();
            QSettings s;
            s.beginGroup("sites");
            for(auto id:s.childGroups()){
                auto item=new QListWidgetItem(s.value(id+"/name").toString()+"    "+s.value(id+"/url").toString(),sites);
                item->setData(Qt::UserRole,id);
            }
        };
        reload();
        action("Install website","list-add",[this,reload]{
            auto url=QUrl::fromUserInput(QInputDialog::getText(this,"Website","HTTPS address").trimmed());
            if(!validSite(url)){info("Enter a full HTTPS address.");return;}
            auto name=nameFor("App name");
            if(name.isEmpty()) return;
            auto id=idFor("web/"+name);
            QSettings s;
            if(s.contains("sites/"+id+"/url")&&!confirm("Replace launcher and reuse its browser profile?")) return;
            s.setValue("sites/"+id+"/name",name);
            s.setValue("sites/"+id+"/url",url);
            pin(id,name,"internet-web-browser","--site");
            reload();
        });
        action("Open site","go-next",[this]{if(auto item=sites->currentItem()) openSite(item->data(Qt::UserRole).toString());});
        action("Remove launcher","list-remove",[this,reload]{
            if(auto item=sites->currentItem()){
                auto id=item->data(Qt::UserRole).toString();
                QFile::remove(apps()+"/ridge-"+id+".desktop");
                QSettings().remove("sites/"+id);
                reload();
            }
        });
    }
    void phone(){
        section("Phone","smartphone","Phone connections","Android & camera");
        text("Pair with KDE Connect for notifications and file transfers. For screen control, connect an Android device by USB, enable USB debugging and approve this computer on the phone.");
        groupTitle("Pair and control");
        action("Pair phone","kdeconnect",[]{launch("avalanche-phone");});
        action("USB control","smartphone",[]{terminal({"scrcpy","--select-usb","--stay-awake"});});
        action("Android app window","window-new",[this]{
            auto id=QInputDialog::getText(this,"Android app","Package ID or ? followed by the app name").trimmed();
            if(!id.isEmpty()) terminal({"scrcpy","--select-usb","--new-display=1280x800","--start-app="+id});
        });
        groupTitle("Camera");
        action("Phone camera","camera-web",[]{terminal({"scrcpy","--select-usb","--video-source=camera","--camera-facing=back","--no-audio"});});
        text("If your phone offers Webcam under USB settings, turn it on and choose the phone as your camera in the meeting app.");
        action("Open webcam preview","camera-photo",[]{launch("kamoso");});
        page->addStretch();
    }
    void migrate(){
        section("Import","folder-download","Import personal files","Folders & browser");
        text("Open your old drive in Dolphin, then choose your Linux home folder or Windows user folder here. Ridge skips links and files you already have.");
        auto folders=new QListWidget;
        for(auto folder:{"Desktop","Documents","Pictures","Videos","Music","Downloads","Favorites","OneDrive"}){
            auto item=new QListWidgetItem(folder,folders);
            item->setCheckState(QString(folder)=="OneDrive"?Qt::Unchecked:Qt::Checked);
        }
        page->addWidget(folders);
        action("Review user folder","folder-open",[this,folders]{
            QString path=QFileDialog::getExistingDirectory(this,"Source profile","/media");
            if(path.isEmpty()||QFileInfo(path).canonicalFilePath()==QFileInfo(home()).canonicalFilePath()) return;
            QStringList sources;
            for(int i=0;i<folders->count();i++){
                auto item=folders->item(i);
                QFileInfo f(QDir(path).filePath(item->text()));
                QFileInfo dest(QDir(home()).filePath(item->text()));
                if(item->checkState()==Qt::Checked && f.isDir()&&!f.isSymLink()&&!dest.isSymLink()&&
                   !f.canonicalFilePath().startsWith(dest.absoluteFilePath()+"/")&&
                   !home().startsWith(f.canonicalFilePath()+"/")) sources<<f.absoluteFilePath();
            }
            if(sources.isEmpty()){info("No selected folders found.");return;}
            if(confirm("Copy these folders to "+home()+"?\n"+sources.join("\n")))
                terminal(QStringList{"rsync","-rt","--ignore-existing","--info=progress2","--"}+sources+QStringList{home()+"/"});
        });
        action("Import in Firefox","internet-web-browser",[]{launch("firefox-esr",{"about:preferences#general"});});
    }
    void cloud(){
        section("Cloud","folder-cloud","Cloud storage","Accounts & transfers");
        text("Connect Google Drive through KDE Online Accounts. For other providers, set up a named rclone remote and select a folder to copy.");
        groupTitle("Connected services");
        action("Online accounts","preferences-system-users",[]{launch("systemsettings",{"kcm_kaccounts"});});
        action("Open Google Drive","folder-cloud",[]{launch("dolphin",{"gdrive:/"});});
        action("Other provider","network-server",[]{terminal({"rclone","config"});});
        groupTitle("Copy a remote folder");
        auto folder=new QLineEdit;
        folder->setPlaceholderText("Remote folder, e.g. work:Reports");
        page->addWidget(folder);
        for(bool up:{false,true}) action(up?"Upload changed files":"Keep a local copy",up?"go-up":"go-down",[this,up,folder]{
            auto remote=folder->text().trimmed();
            if(!QRegularExpression("^[a-zA-Z0-9][a-zA-Z0-9_. -]*:.*$").match(remote).hasMatch()){info("Enter a configured remote and folder.");return;}
            auto local=QFileDialog::getExistingDirectory(this,"Local folder",home());
            if(local.isEmpty()) return;
            auto src=up?local:remote,dest=up?remote:local;
            if(confirm("Copy "+src+" to "+dest+"? Changed files at the destination can be replaced. No other files are removed."))
                terminal({"rclone","copy","--progress","--",src,dest});
        });
        page->addStretch();
    }
    void storage(){
        section("Storage","drive-harddisk","Manage downloads","Cleanup & disk space");
        text("You can review older downloads before moving them to Trash. The list skips folders, links, hidden files and unfinished downloads.");
        groupTitle("Minimum age in days");
        auto days=new QComboBox;
        days->addItems({"30","60","90","180"});
        page->addWidget(days);
        auto files=new QListWidget;
        files->setSelectionMode(QAbstractItemView::ExtendedSelection);
        files->setMinimumHeight(96);
        page->addWidget(files);
        auto scan=[days,files]{
            files->clear();
            for(auto f:oldDownloads(days->currentText().toInt())){
                auto item=new QListWidgetItem(QLocale().formattedDataSize(f.size())+"    "+f.fileName(),files);
                item->setData(Qt::UserRole,f.absoluteFilePath());
                item->setData(Qt::UserRole+1,f.lastModified());
            }
        };
        connect(days,&QComboBox::currentIndexChanged,this,scan);
        action("Find older files","edit-find",scan);
        action("Move selection to Trash","user-trash",[files,scan]{
            auto list=files->selectedItems();
            if(list.isEmpty()||!confirm(QString("Trash %1 files?").arg(list.size()))) return;
            for(auto item:list){
                QFileInfo f(item->data(Qt::UserRole).toString());
                if(!f.isSymLink()&&f.isFile()&&f.lastModified()==item->data(Qt::UserRole+1).toDateTime()&&!QFile::moveToTrash(f.filePath())) info("Could not trash "+f.fileName());
            }
            scan();
        });
        auto autoTrash=new QCheckBox("At login, move downloads older than 90 days to Trash");
        autoTrash->setChecked(QSettings().value("autoTrash",false).toBool());
        connect(autoTrash,&QCheckBox::clicked,this,[autoTrash](bool on){
            if(on && !confirm("At each Plasma login, move regular files in Downloads older than 90 days to Trash, even if they are not selected?")){
                autoTrash->setChecked(false); return;
            }
            QSettings().setValue("autoTrash",on);
        });
        page->addWidget(autoTrash);
        action("Review unused Flatpak runtimes","application-x-addon",[]{terminal({"flatpak","uninstall","--user","--unused"});});
    }
    void pins(){
        section("Shelf","folder-favorites","File shelf","Pinned files");
        text("Pin files here or in Dolphin for quick access. Unpinning a file leaves it where it is.");
        page->addWidget(shelf);
        auto reload=[this]{shelf->clear();shelf->addItems(QSettings().value("shelf").toStringList());};
        reload();
        connect(shelf,&QListWidget::itemActivated,this,[](QListWidgetItem *item){launch("dolphin",{"--select",item->text()});});
        action("Pin files","list-add",[this,reload]{
            auto list=QSettings().value("shelf").toStringList()+QFileDialog::getOpenFileNames(this,"Pin files");
            list.removeDuplicates();
            QSettings().setValue("shelf",list);
            reload();
        });
        action("Unpin selection","list-remove",[this,reload]{
            auto list=QSettings().value("shelf").toStringList();
            for(auto item:shelf->selectedItems()) list.removeAll(item->text());
            QSettings().setValue("shelf",list);
            reload();
        });
    }
public:
    Studio(int tab){
        setWindowTitle("Avalanche Desktop");
        setWindowIcon(QIcon::fromTheme("preferences-desktop"));
        buildHorizon(this,nav,panes);
        deskPage(); graphics(); web(); phone(); migrate(); cloud(); storage(); pins();
        section("Captions","audio-input-microphone","Live English captions","Desktop audio");
        text("Captions follow the sound playing on your computer, even offline. Ridge processes four seconds at a time without saving audio or using your microphone. To stop, close the caption window.");
        groupTitle("Local transcription");
        action("Show captions","media-playback-start",[this]{
            if(!captions) captions=new Captions;
            captions->show(); captions->raise();
        });
        page->addStretch();
        connect(nav,&QListWidget::currentRowChanged,panes,&QStackedWidget::setCurrentIndex);
        nav->setCurrentRow(qBound(0,tab,panes->count()-1));
    }
};
int main(int argc,char **argv){
    QApplication app(argc,argv);
    app.setOrganizationName("Avalanche");
    app.setApplicationName("Ridge");
    app.setDesktopFileName("ridge-desktop");
    auto a=app.arguments();
    if(a.value(1)=="--cleanup"){
        if(!QSettings().value("autoTrash",false).toBool()) return 0;
        int count=0;
        for(const auto &f:oldDownloads(90)) if(QFile::moveToTrash(f.absoluteFilePath())) ++count;
        if(count) launch("notify-send",{"Downloads",QString("Moved %1 older files to Trash").arg(count)});
        return 0;
    }
    if(a.value(1)=="--site"){openSite(a.value(2));return 0;}
    if(a.value(1)=="--profile"){startProfile(a.value(2));return 0;}
    if(a.value(1)=="--captions"){(new Captions)->show();return app.exec();}
    if(a.value(1)=="--pin"){
        auto list=QSettings().value("shelf").toStringList()+a.mid(2);
        list.removeDuplicates();
        QSettings().setValue("shelf",list);
        a[1]="7";
    }
    Studio ui(a.value(1).toInt());
    ui.show();
    return app.exec();
}
