//===========================================
//  Lumina-DE source code
//  Copyright (c) 2016, Ken Moore
//  Available under the 3-clause BSD license
//  See the LICENSE file for full details
//===========================================
//  Session supervisor. Runs inside the compositor (started by the
//  Wayfire configuration), starts the desktop process, and ends the
//  session when the desktop process finishes.
//===========================================
#include <QObject>
#include <QProcess>
#include <QDebug>
#include <QList>

class LSession : public QObject{
	Q_OBJECT
private:
	QList<QProcess*> PROCS;
	bool stopping;

	void stopCompositor();

private slots:
	void stopall();

	void procFinished();

	void startProcess(QString ID, QString command, QStringList args = QStringList());
	void startHelper(QString ID, QString setting, QString defaultCommand);

public:
	LSession(){
	  stopping = false;
	}
	~LSession(){ }

	void start();

	void checkFiles();

};
