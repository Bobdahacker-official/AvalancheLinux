#pragma once
#include <QtWidgets>

// Breeze symbolic icons can arrive in the light theme's ink on a dark panel.
inline QIcon horizonIcon(const QString &name,int size){
    QIcon theme=QIcon::fromTheme(name,QIcon::fromTheme("applications-system"));
    QIcon result;
    for(int scale : {1,2}){
        QPixmap pm=theme.pixmap(size*scale);
        if(pm.isNull()) continue;
        const auto img=pm.toImage();
        int bright=0,opaque=0;
        for(int y=0;y<img.height();++y){
            for(int x=0;x<img.width();++x){
                QColor c=img.pixelColor(x,y);
                if(c.alpha()<64) continue;
                ++opaque;
                if(c.lightness()>90) ++bright;
            }
        }
        if(opaque && bright*10<opaque){
            QPainter tint(&pm);
            tint.setCompositionMode(QPainter::CompositionMode_SourceIn);
            tint.fillRect(pm.rect(),QColor("#eeeafc"));
        }
        pm.setDevicePixelRatio(scale);
        result.addPixmap(pm);
    }
    return result;
}

class HorizonBanner final : public QWidget {
    QString title;
public:
    explicit HorizonBanner(const QString &name):title(name) {
        setAccessibleName(name);
        setFixedHeight(128);
    }
    void paintEvent(QPaintEvent *) override {
        static const QPixmap panorama("/usr/share/backgrounds/avalanche/Horizon.jpg");
        QPainter p(this);
        p.setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        QPainterPath clip;
        clip.addRoundedRect(rect(),15,15);
        p.setClipPath(clip);
        p.fillRect(rect(),QColor("#453b69"));
        if(!panorama.isNull()){
            QSize scaled=panorama.size().scaled(size(),Qt::KeepAspectRatioByExpanding);
            QRect target(QPoint((width()-scaled.width())/2,qRound((height()-scaled.height())*.39)),scaled);
            p.drawPixmap(target,panorama);
        }
        QFont heading=font();
        heading.setWeight(QFont::ExtraBold);
        heading.setPixelSize(25);
        p.setFont(heading);
        auto box=rect().adjusted(22,0,-22,0);
        int flags=Qt::AlignVCenter|Qt::AlignLeft|Qt::TextWordWrap;
        for(int i=4;i>0;--i){
            p.setPen(QColor(22,14,38,48));
            p.drawText(box.translated(0,i),flags,title);
        }
        p.setPen(Qt::white);
        p.drawText(box,flags,title);
    }
};

inline void buildHorizon(QWidget *window,QListWidget *nav,QStackedWidget *panes){
    window->resize(902,636);
    window->setObjectName("studio");
    auto row=new QHBoxLayout(window);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(0);
    auto bar=new QWidget;
    bar->setObjectName("rail");
    bar->setFixedWidth(182);
    auto rail=new QVBoxLayout(bar);
    rail->setContentsMargins(12,17,12,16);
    rail->setSpacing(16);
    auto brand=new QHBoxLayout;
    brand->setContentsMargins(10,0,0,0);
    brand->setSpacing(10);
    auto logo=new QLabel;
    QIcon mark("/usr/share/icons/hicolor/scalable/apps/avalanche-start.svg");
    logo->setPixmap(mark.pixmap(32,32));
    brand->addWidget(logo);
    auto label=new QLabel("Avalanche");
    label->setObjectName("brand");
    brand->addWidget(label,1);
    rail->addLayout(brand);
    nav->setObjectName("nav");
    nav->setIconSize(QSize(18,18));
    nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    rail->addWidget(nav,1);
    auto version=new QLabel("Ridge  3.5   ·   Plasma");
    version->setObjectName("version");
    version->setAlignment(Qt::AlignCenter);
    rail->addWidget(version);
    row->addWidget(bar);
    row->addWidget(panes,1);
    window->setStyleSheet(R"(
        QWidget { color:#f6f4ff; font-size:14px; }
        #studio, #page, QScrollArea { background:#171623; border:none; }
        #rail, QListWidget#nav { background:#201f30; border:none; padding:0; }
        #brand { font-size:16px; font-weight:bold; }
        #version { color:#bbb3d6; font-size:13px; }
        QListWidget { background:#262538; border:none; border-radius:10px; padding:6px; }
        QListWidget::item { padding:9px; border-radius:10px; }
        QListWidget#nav::item { padding:12px 10px; margin:2px 0; }
        QListWidget::item:hover { background:#383451; }
        QListWidget::item:selected { background:#453b69; color:white; }
        QToolButton { background:#262538; padding:8px; border:1px solid transparent; border-radius:10px; }
        QToolButton:hover { background:#3c3857; }
        QToolButton:pressed { background:#453b69; }
        QLineEdit,QComboBox,QComboBox QAbstractItemView { background:#29283a; padding:9px 12px; border:1px solid #403d55; border-radius:12px; }
        QToolButton:focus,QLineEdit:focus,QComboBox:focus { border-color:#aa95f4; }
        QComboBox:disabled { color:#aaa4bf; }
        QCheckBox { padding:5px 0; }
    )");
}
