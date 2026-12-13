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


// Let the model carry the searchable subtitle as well as the accessible text.
class SectionDelegate final: public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem &o,const QModelIndex &) const override {
        return {200,qMax(54,o.fontMetrics.height()*2+16)};
    }
    void paint(QPainter *p,const QStyleOptionViewItem &o,const QModelIndex &i) const override {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        auto box=o.rect.adjusted(0,2,0,-2);
        bool selected=o.state & QStyle::State_Selected;
        p->setPen(Qt::NoPen);
        if(selected || (o.state & QStyle::State_MouseOver)){
            p->setBrush(QColor(selected?"#404048":"#34343b"));
            p->drawRoundedRect(box,8,8);
        }
        if(selected){
            p->setBrush(QColor("#c5b4ff"));
            p->drawRoundedRect(QRect(box.x(),box.center().y()-10,3,20),1.5,1.5);
        }
        auto icon=qvariant_cast<QIcon>(i.data(Qt::DecorationRole));
        icon.paint(p,QRect(box.x()+13,box.center().y()-11,22,22));
        auto text=box.adjusted(46,0,-6,0);
        auto font=o.font;
        font.setWeight(QFont::DemiBold);
        p->setFont(font);
        p->setPen(QColor("#f6f6f8"));
        p->drawText(text.adjusted(0,0,0,-18),Qt::AlignVCenter,i.data().toString());
        font.setWeight(QFont::Normal);
        font.setPixelSize(12);
        p->setFont(font);
        p->setPen(QColor("#c0bec9"));
        p->drawText(text.adjusted(0,19,0,0),Qt::AlignVCenter,
                    p->fontMetrics().elidedText(i.data(Qt::UserRole).toString(),Qt::ElideRight,text.width()));
        p->restore();
    }
};

inline void buildHorizon(QWidget *window,QListWidget *nav,QStackedWidget *panes){
    window->resize(944,620);
    window->setObjectName("studio");
    auto row=new QHBoxLayout(window);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(0);
    auto bar=new QWidget;
    bar->setObjectName("rail");
    bar->setFixedWidth(236);
    auto rail=new QVBoxLayout(bar);
    rail->setContentsMargins(10,14,10,10);
    rail->setSpacing(10);
    auto search=new QLineEdit;
    search->setPlaceholderText("Find a setting");
    search->setAccessibleName("Find a setting");
    search->setClearButtonEnabled(true);
    search->addAction(horizonIcon("edit-find",16),QLineEdit::LeadingPosition);
    rail->addWidget(search);
    auto empty=new QLabel("No settings found");
    empty->setAlignment(Qt::AlignCenter);
    empty->hide();
    rail->addWidget(empty);
    nav->setObjectName("nav");
    nav->setItemDelegate(new SectionDelegate(nav));
    nav->setMouseTracking(true);
    nav->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    nav->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    rail->addWidget(nav,1);
    row->addWidget(bar);
    row->addWidget(panes,1);
    auto find=new QShortcut(QKeySequence::Find,window);
    QObject::connect(find,&QShortcut::activated,search,[search]{search->setFocus();search->selectAll();});
    auto reset=new QShortcut(QKeySequence(Qt::Key_Escape),search);
    reset->setContext(Qt::WidgetShortcut);
    QObject::connect(reset,&QShortcut::activated,search,[search,nav]{search->clear();nav->setFocus();});
    QObject::connect(search,&QLineEdit::textChanged,window,[nav,empty,panes](QString q){
        int first=-1;
        for(int n=0;n<nav->count();++n){
            auto item=nav->item(n);
            QString terms=item->text()+" "+item->data(Qt::UserRole).toString()+" "+item->toolTip();
            for(auto action:panes->widget(n)->findChildren<QToolButton*>()) terms+=" "+action->text();
            bool match=terms.contains(q.trimmed(),Qt::CaseInsensitive);
            item->setHidden(!match);
            if(match && first<0) first=n;
        }
        empty->setVisible(first<0);
        if(first>=0 && (!nav->currentItem() || nav->currentItem()->isHidden())) nav->setCurrentRow(first);
    });
    QObject::connect(search,&QLineEdit::returnPressed,nav,[nav]{nav->setFocus();});
    window->setStyleSheet(R"(
        QWidget { color:#f4f4f6; font-size:14px; }
        #studio,#page,QScrollArea,QDialog { background:#202024; border:none; }
        #rail { background:#29292e; border-right:1px solid #18181b; }
        QListWidget#nav { background:transparent; border:none; padding:0; outline:0; }
        #heading { font-size:25px; font-weight:700; padding:0 0 4px; }
        #subhead { font-weight:600; padding-top:8px; }
        #detail { color:#c3c3cc; }
        QListWidget { background:#2c2c31; border:1px solid #3b3b41; border-radius:10px; padding:4px; }
        QListWidget::item { padding:10px; border-bottom:1px solid #3b3b41; }
        QListWidget::item:hover { background:#35353b; }
        QListWidget::item:selected { background:#454250; color:white; }
        QToolButton,QPushButton { background:#343439; border:1px solid #494950; padding:8px 12px; border-radius:8px; }
        QToolButton[primary="true"] { background:#574778; border-color:#786598; }
        QToolButton[danger="true"] { color:#ffa7a4; }
        QToolButton:hover,QPushButton:hover { background:#484850; }
        QToolButton:pressed { background:#24242b; }
        QLineEdit,QComboBox,QComboBox QAbstractItemView { background:#2d2d32; padding:9px 12px; border:1px solid #45454c; border-radius:8px; }
        #rail QLineEdit { background:#212126; }
        QToolButton:focus,QPushButton:focus,QLineEdit:focus,QComboBox:focus,QListWidget:focus { border-color:#b7a7ed; }
        QComboBox:disabled { color:#929199; }
        QCheckBox { padding:6px 0; }
    )");
}
