//===========================================
//  Lumina-DE source code
//  Copyright (c) 2017, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
// This is a drag and drop capable version of the QTabBar
//===========================================
#ifndef _LUMINA_TEXT_EDITOR_DND_TABWIDGET_H
#define _LUMINA_TEXT_EDITOR_DND_TABWIDGET_H

#include <QTabBar>
#include <QTabWidget>
#include <QMouseEvent>
#include <QDebug>
#include <QDrag>
#include <QFile>
#include <QMimeData>
#include <QMenu>
#include <QAction>

//Data type of a dragged tab: the full path of its file. Only the tab bar of a lumina-textedit window
// takes it, so a tab dropped anywhere else (the desktop, another program) is not taken by that
// program as a file, and becomes a window of its own.
#define LTE_TAB_MIMETYPE QString("application/x-lumina-textedit-tab")

class DnDTabBar : public QTabBar{
	Q_OBJECT
signals:
	void DetachTab(int); //
	void DroppedIn(QStringList); //The full path of some file(s)
	void DraggedOut(int, Qt::DropAction); //The tab number dragged/accepted by another app, and which action was accepted

private:
	QMenu *tabMenu;
	QString selTab;

private slots:
	void slotDetachTab(){
	  //qDebug() << "Detach Tab:" << selTab;
	  int tab = tabMenu->whatsThis().toInt();
	  if(tab>=0){ emit DetachTab(tab); }
	}
public:
	DnDTabBar(QWidget *parent) : QTabBar(parent){
	  this->setAcceptDrops(true);
	  this->setMouseTracking(true);
	  tabMenu = new QMenu(this);
	  tabMenu->addAction(tr("Detach Tab"), this, SLOT(slotDetachTab()) );
	}
	~DnDTabBar(){

	}



protected:
	virtual void mousePressEvent(QMouseEvent *ev){
	  int tab = this->tabAt(ev->pos());
	  if(ev->button() == Qt::LeftButton && tab>=0){
	    selTab = this->tabWhatsThis(tab);
	  }
	  QTabBar::mousePressEvent(ev);
	}

	virtual void mouseMoveEvent(QMouseEvent *ev){
          //qDebug() << "Got Move Event:" << this->geometry() << ev->pos();
	  QWidget *parent = this->parentWidget(); //top-level parent widget
          while(parent->parentWidget()!=0 && !parent->isWindow()){ parent = parent->parentWidget(); }
	  if(!selTab.isEmpty() && !QRect(QPoint(0,0), parent->size()).contains( this->mapTo(parent, ev->pos())) ){
            //qDebug() << "Got Mouse outside of parent:" << parent->geometry() << this->geometry() << this->mapTo(parent, ev->pos());
            //if(ev->button()!=Qt::LeftButton){ QTabBar::mouseMoveEvent(ev); return; }
	    qDebug() << "Starting Drag:" << this->geometry() << ev->pos();
	    QString tab = selTab;
            QMouseEvent release(QEvent::MouseButtonRelease, ev->position(), ev->globalPosition(), ev->button(), ev->buttons(), ev->modifiers()); //stack event (a heap one leaked on every drag)
            this->mouseReleaseEvent(&release); //will reset selTab
	    //this->update();
	     QDrag *drag = new QDrag(this);
              QMimeData *mimeData = new QMimeData;
              mimeData->setData(LTE_TAB_MIMETYPE, tab.toUtf8());
	      //qDebug() << "Start Drag:" << this->tabWhatsThis(tab);
              drag->setMimeData(mimeData);
	      Qt::DropAction dropAction = drag->exec(Qt::MoveAction | Qt::CopyAction, Qt::MoveAction);
	      //Convert the tab->number and emit. The result of the drag says where the tab went:
	      //  MoveAction: the tab bar of another lumina-textedit window took it (the tab is closed here)
	      //  CopyAction: it was put back on this tab bar (nothing to do)
	      //  nothing took it: it was dropped outside, and becomes a window of its own
              for(int i=0; i<this->count(); i++){
	        if(this->tabWhatsThis(i) != tab){ continue; }
	        this->setCurrentIndex(i);
	        if(dropAction == Qt::MoveAction){ this->emit DraggedOut(i, dropAction); }
	        else if(dropAction == Qt::IgnoreAction && this->count()>1){ this->emit DetachTab(i); } //(the only tab of a window is left where it is)
	        break;
 	      }
	    return;
	  }
	  QTabBar::mouseMoveEvent(ev);
	}

	virtual void mouseReleaseEvent(QMouseEvent *ev){
 	  int tab = this->tabAt(ev->pos());
	  if(ev->button() == Qt::RightButton && tab>=0){
	    tabMenu->setWhatsThis(QString::number(tab));
	    tabMenu->popup(ev->globalPosition().toPoint());
	  }
	  selTab.clear(); //reset this flag - not in a drag right now
	  QTabBar::mouseReleaseEvent(ev);
	}

	virtual void dragEnterEvent(QDragEnterEvent *ev){
	  //qDebug() << "Got Drag Enter Event:" << ev->mimeData()->hasUrls();
	  if(ev->mimeData()->hasFormat(LTE_TAB_MIMETYPE)){
	    ev->acceptProposedAction(); //a tab: from another window, or our own tab being put back
	  }else if(ev->mimeData()->hasUrls() && ev->source()!=this){
	    ev->acceptProposedAction();
	  }
	}

	virtual void dragMoveEvent(QDragMoveEvent *ev){
	  //qDebug() << "Got Drag Move Event:" << ev->mimeData()->hasUrls();
	  if(ev->mimeData()->hasFormat(LTE_TAB_MIMETYPE)){
	    ev->accept();
	  }else if(ev->mimeData()->hasUrls() && ev->source()!=this){
	    ev->accept();
	  }
	}

	virtual void dropEvent(QDropEvent *ev){
	  //qDebug() << "Got Drop Event:" << ev->mimeData()->hasUrls();
	  if(ev->mimeData()->hasFormat(LTE_TAB_MIMETYPE)){
	    if(ev->source()==this){
	      //Our own tab was put back: tell the drag that nothing has to happen
	      ev->setDropAction(Qt::CopyAction);
	      ev->accept();
	    }else{
	      //A tab of another lumina-textedit window: open its file here, the other window closes its tab
	      QString path = QString::fromUtf8( ev->mimeData()->data(LTE_TAB_MIMETYPE) );
	      if(QFile::exists(path)){
	        ev->setDropAction(Qt::MoveAction);
	        ev->accept();
	        this->emit DroppedIn(QStringList() << path);
	      }
	    }
	  }else if(ev->mimeData()->hasUrls() && ev->source()!=this){
	    QStringList files;
	    for(int i=0; i<ev->mimeData()->urls().length(); i++){
	      QString path = ev->mimeData()->urls().at(i).toLocalFile();
	      if(QFile::exists(path)){ files << path; }
	    }
	    //qDebug() << "[DROP] URLS:" << ev->mimeData()->urls() << "Files:" << files;
	    if(!files.isEmpty() && (ev->proposedAction()==Qt::CopyAction || ev->proposedAction()==Qt::MoveAction)){
	      ev->setDropAction(Qt::MoveAction);
	      ev->accept();
	      this->emit DroppedIn(files);
	    }
	  }
	}
};

class DnDTabWidget : public QTabWidget{
	Q_OBJECT
private:
	DnDTabBar *TB;
public:
	DnDTabWidget(QWidget *parent) : QTabWidget(parent){
	  TB = new DnDTabBar(this);
	  this->setTabBar(TB);
	  this->setTabsClosable(true);
	  this->setMovable(true);
	}
	~DnDTabWidget(){}

	DnDTabBar* dndTabBar(){ return TB; }
};

#endif
