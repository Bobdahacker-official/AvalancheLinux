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
    return brand+"  "+read(path+"device")+"   ·   "+QFileInfo(path+"driver").canonicalFilePath().section('/',-1)+"   ·   "+slot;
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

class Studio final: public QWidget {
    QListWidget *nav=new QListWidget;
    QStackedWidget *panes=new QStackedWidget;
    QVBoxLayout *page=nullptr;
    Desks desks;
    QLabel *status=new QLabel;
    QListWidget *layouts=new QListWidget;
    QComboBox *gpu=new QComboBox;
    QComboBox *fps=new QComboBox;
    QCheckBox *game=new QCheckBox("Fullscreen through Gamescope");
    QLineEdit *exe=new QLineEdit;
    QLineEdit *args=new QLineEdit;
    QListWidget *sites=new QListWidget;
    QListWidget *shelf=new QListWidget;
    QPointer<Captions> captions;

    void section(QString name,QString icon,QString title){
        nav->addItem(new QListWidgetItem(QIcon::fromTheme(icon),name));
        auto view=new QWidget;
        panes->addWidget(view);
        page=new QVBoxLayout(view);
        page->setContentsMargins(24,12,24,18);
        page->setSpacing(10);
        auto head=new QLabel(title);
        head->setObjectName("heading");
        page->addWidget(head);
    }
    void text(QString s){
        auto l=new QLabel(s);
        l->setWordWrap(true);
        page->addWidget(l);
    }
    template<class Func> void action(QString name,QString icon,Func fn){
        auto b=new QPushButton(QIcon::fromTheme(icon),name);
        page->addWidget(b);
        connect(b,&QPushButton::clicked,this,fn);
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
        section("Desks","preferences-desktop-virtual","Pick up a project");
        text("Save apps and their positions on this desktop. Restore reuses open windows and launches missing apps once. Save documents separately.");
        page->addWidget(layouts);
        action("Save this desk","document-save",[this]{
            auto name=nameFor("Save desk");
            if(name.isEmpty()) return;
            if(QSettings().contains("desks/"+name) && !confirm("Replace this desk?")) return;
            status->setText(desks.run("save",name));
        });
        action("Restore selected desk","view-restore",[this]{if(auto item=layouts->currentItem()) restore(item->text());});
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
        section("Graphics","video-display","Choose a GPU per application");
        gpu->addItem("System default",QString());
        for(auto slot:gpuIds()) gpu->addItem(gpuLabel(slot),slot);
        page->addWidget(gpu);
        exe->setPlaceholderText("Program path");
        page->addWidget(exe);
        action("Select executable","document-open",[this]{
            auto file=QFileDialog::getOpenFileName(this,"Program","/usr/bin");
            if(!file.isEmpty()) exe->setText(file);
        });
        args->setPlaceholderText("Arguments, e.g. --new-window");
        page->addWidget(args);
        page->addWidget(game);
        fps->addItems({"60","90","120","144","30"});
        fps->setEnabled(false);
        connect(game,&QCheckBox::toggled,fps,&QWidget::setEnabled);
        page->addWidget(fps);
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
        section("Web apps","internet-web-browser","Give a website its own profile");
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
        action("Open selected site","go-next",[this]{if(auto item=sites->currentItem()) openSite(item->data(Qt::UserRole).toString());});
        action("Remove launcher and retain data","list-remove",[this,reload]{
            if(auto item=sites->currentItem()){
                auto id=item->data(Qt::UserRole).toString();
                QFile::remove(apps()+"/ridge-"+id+".desktop");
                QSettings().remove("sites/"+id);
                reload();
            }
        });
    }
    void phone(){
        section("Phone","smartphone","Use your phone from Plasma");
        text("Pair with KDE Connect for notifications and file transfers. For screen control, connect an Android device by USB, enable USB debugging and approve this computer on the phone.");
        action("Set up phone sharing","kdeconnect",[]{launch("avalanche-phone");});
        action("Control phone over USB","smartphone",[]{terminal({"scrcpy","--select-usb","--stay-awake"});});
        action("Open Android app in a separate display","window-new",[this]{
            auto id=QInputDialog::getText(this,"Android app","Package ID or ? followed by the app name").trimmed();
            if(!id.isEmpty()) terminal({"scrcpy","--select-usb","--new-display=1280x800","--start-app="+id});
        });
        action("View Android camera","camera-web",[]{terminal({"scrcpy","--select-usb","--video-source=camera","--camera-facing=back","--no-audio"});});
        text("For video calls, select Webcam in the phone’s USB settings on UVC-capable phones. Choose that camera in your meeting app.");
        action("Open webcam preview","camera-photo",[]{launch("kamoso");});
        page->addStretch();
    }
    void migrate(){
        section("Import","folder-download","Move your files to Ridge");
        text("Mount your old drive in Dolphin, then select your former home or Windows user folder. Existing files are skipped. Links are excluded.");
        auto folders=new QListWidget;
        for(auto folder:{"Desktop","Documents","Pictures","Videos","Music","Downloads","Favorites","OneDrive"}){
            auto item=new QListWidgetItem(folder,folders);
            item->setCheckState(QString(folder)=="OneDrive"?Qt::Unchecked:Qt::Checked);
        }
        page->addWidget(folders);
        action("Select a user folder and review","folder-open",[this,folders]{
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
        action("Import browser data in Firefox","internet-web-browser",[]{launch("firefox-esr",{"about:preferences#general"});});
    }
    void cloud(){
        section("Cloud","folder-cloud","Access files online or offline");
        text("Connect Google Drive through KDE Online Accounts. For other providers, set up a named rclone remote and select a folder to copy.");
        action("Online accounts","preferences-system-users",[]{launch("systemsettings",{"kcm_kaccounts"});});
        action("Open Google Drive","folder-cloud",[]{launch("dolphin",{"gdrive:/"});});
        action("Connect another provider","network-server",[]{terminal({"rclone","config"});});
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
        section("Storage","drive-harddisk","Keep downloads under control");
        text("Move older downloads to Trash for review. Folders, links, hidden files and partial downloads stay in place.");
        auto days=new QComboBox;
        days->addItems({"30","60","90","180"});
        page->addWidget(days);
        auto files=new QListWidget;
        files->setSelectionMode(QAbstractItemView::ExtendedSelection);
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
        action("Find files older than the selected days","edit-find",scan);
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
        section("Shelf","folder-favorites","Keep files handy");
        text("Pin files from Dolphin or choose them here. Removing a pin keeps the file.");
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
        resize(880,600);
        auto row=new QHBoxLayout(this);
        nav->setFixedWidth(188);
        auto rail=new QVBoxLayout;
        auto logo=new QLabel("  ▲   AVALANCHE");
        logo->setStyleSheet("color:#c6b2ff;font-weight:bold;letter-spacing:2px;padding:15px 0");
        rail->addWidget(logo);
        rail->addWidget(nav);
        auto version=new QLabel("   RIDGE    /    3.5");
        version->setStyleSheet("color:#aba1c9;font-size:11px;letter-spacing:1px;padding:10px 0");
        rail->addWidget(version);
        row->addLayout(rail);
        row->addWidget(panes,1);
        setStyleSheet(R"(
            QWidget { background:#151423; color:#f6f4ff; font-size:14px; }
            QListWidget { background:#211f33; border:1px solid #333049; border-radius:13px; padding:7px; }
            QListWidget::item { padding:11px 9px; border-radius:8px; }
            QListWidget::item:hover { background:#35314d; }
            QListWidget::item:selected { background:#584598;color:white; }
            QPushButton { background:#2d2945;border:1px solid #433d61;border-radius:9px;
                padding:11px 14px;text-align:left;font-weight:500; }
            QPushButton:hover { background:#44396b; }
            QPushButton:pressed { background:#584598; }
            QPushButton:focus, QLineEdit:focus, QComboBox:focus { border:1px solid #ba9bff; }
            QLabel { color:#ccc6df; padding:4px 0; }
            QLabel#heading { font-size:24px; font-weight:bold; color:#faf8ff; padding:10px 0; }
            QLineEdit,QComboBox { padding:9px 12px; background:#201e31; border-radius:8px; border:1px solid #494362; }
            QComboBox:disabled { color:#9992af; }
            QCheckBox { padding:6px 0; }
        )");
        deskPage(); graphics(); web(); phone(); migrate(); cloud(); storage(); pins();
        section("Captions","audio-input-microphone","Live English captions");
        text("Transcribe the default audio output on this computer in four-second chunks. No microphone, recording or network connection is needed. Close the caption window to stop.");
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
