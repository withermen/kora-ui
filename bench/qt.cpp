#include <QApplication>
#include <QWidget>
#include <QKeyEvent>
#include <QPainter>

class Note final : public QWidget {
    QString note;
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#151523"));
        p.setPen(Qt::white);
        QFont f("Sans");
        f.setPixelSize(26);
        f.setBold(true);
        p.setFont(f);
        p.drawText(40,62,"Notlar");
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#262636"));
        p.drawRoundedRect(36,96,728,368,18,18);
        p.setBrush(QColor(note.length()%2 ? "#48ccac" : "#b89afa"));
        p.drawRoundedRect(664,42,100,20,10,10);
        f.setPixelSize(18);
        f.setBold(false);
        p.setPen(Qt::white);
        p.setFont(f);
        p.drawText(60,138,note);
    }
    void keyPressEvent(QKeyEvent *e) override {
        if (e->key()==Qt::Key_Escape) { close(); return; }
        if (e->key()==Qt::Key_Backspace) note.chop(1);
        else if (note.size()<48 && e->text().size()==1 &&
                 QString(" abcdefghijklmnopqrstuvwxyz").contains(e->text())) note+=e->text();
        update(60,116,680,32);
        update(660,40,108,24);
    }
};
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    Note w;
    w.setWindowFlags(Qt::FramelessWindowHint);
    w.setGeometry(0,0,800,500);
    w.show();
    return app.exec();
}
