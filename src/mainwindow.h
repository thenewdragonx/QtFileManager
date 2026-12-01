#pragma once
#include <QMainWindow>
#include <QStringList>
#include <QHash>
class QFileSystemModel; class QTreeView;
namespace Ui { class MainWindow; }
class MainWindow : public QMainWindow {
 Q_OBJECT
public: explicit MainWindow(QWidget *parent=nullptr); ~MainWindow() override;
private:
 Ui::MainWindow *ui; QFileSystemModel *model;
 struct History { QStringList paths; int pos=-1; };
 QHash<QTreeView*,History> histories;
 QTreeView *view() const; QString path() const; QStringList selection() const;
 void tab(const QString &); void navigate(const QString &,bool=true); void history(int); void refreshAddress();
 void transfer(bool); void paste(); void remove(); void rename(); void create(bool); void inspect();
 QStringList clipboard; bool cut=false;
};
