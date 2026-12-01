#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "ntfs.h"
#include "ntfs_qt.h"
#include <QtWidgets>
#include <QStorageInfo>
#include <QStandardPaths>
#include <QSettings>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QDesktopServices>
#include <QUrl>
#include <QMimeData>
#include <QImageReader>
#include <QDirIterator>
#include <QtConcurrent>
#include <QFutureWatcher>
#include <atomic>
#include <memory>
// Копирование без перезаписи и без следования по символическим ссылкам.
static bool copyEntry(const QString &s,const QString &t,const std::atomic_bool &cancel){
 if(cancel.load())return false;
 QFileInfo f(s); if(f.isSymLink() || QFileInfo::exists(t) || QFileInfo(t).isSymLink()) return false;
 if(!f.isDir()) {if(!f.isFile())return false;QFile in(s),out(t);if(!in.open(QIODevice::ReadOnly)||!out.open(QIODevice::WriteOnly|QIODevice::NewOnly))return false;bool ok=true;while(!in.atEnd()){auto a=in.read(1024*1024);if(cancel.load()||a.isEmpty()||out.write(a)!=a.size()){ok=false;break;}}ok=ok&&out.flush();out.close();if(!ok)QFile::remove(t);return ok;}
 if(!QDir().mkdir(t)) return false;
 for(const auto &e:QDir(s).entryInfoList(QDir::AllEntries|QDir::NoDotAndDotDot|QDir::Hidden|QDir::System))
  if(!copyEntry(e.absoluteFilePath(),QDir(t).filePath(e.fileName()),cancel)) return false;
 return true;
}
MainWindow::MainWindow(QWidget *p):QMainWindow(p),ui(new Ui::MainWindow),model(new QFileSystemModel(this)){
 ui->setupUi(this); model->setReadOnly(true); model->setRootPath(QDir::rootPath());
 model->setFilter(QDir::AllEntries|QDir::NoDotAndDotDot|QDir::AllDirs);
 ui->splitter->setStretchFactor(1,1); ui->splitter->setSizes({190,900}); ui->tabs->setTabsClosable(true);
 auto *bar=addToolBar(tr("Навигация")); auto *file=menuBar()->addMenu(tr("Файл")); auto *edit=menuBar()->addMenu(tr("Правка")); auto *display=menuBar()->addMenu(tr("Вид"));
 auto add=[&](QMenu *m,QString label,QString icon,QStyle::StandardPixmap fallback,QKeySequence key,auto fn){auto *a=new QAction(QIcon::fromTheme(icon,style()->standardIcon(fallback)),label,this); a->setShortcut(key); connect(a,&QAction::triggered,this,fn); m->addAction(a); bar->addAction(a);};
 add(display,tr("Назад"),"go-previous",QStyle::SP_ArrowBack,QKeySequence::Back,[this]{history(-1);});
 add(display,tr("Вперёд"),"go-next",QStyle::SP_ArrowForward,QKeySequence::Forward,[this]{history(1);});
 add(display,tr("Вверх"),"go-up",QStyle::SP_ArrowUp,QKeySequence(Qt::ALT|Qt::Key_Up),[this]{QDir d(path()); if(d.cdUp())navigate(d.absolutePath());});
 add(file,tr("Новая вкладка"),"tab-new",QStyle::SP_FileDialogNewFolder,QKeySequence(Qt::CTRL|Qt::Key_T),[this]{tab(path());});
 add(file,tr("Новая папка"),"folder-new",QStyle::SP_FileDialogNewFolder,QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_N),[this]{create(true);});
 add(file,tr("Новый файл"),"document-new",QStyle::SP_FileIcon,QKeySequence(),[this]{create(false);});
 add(edit,tr("Копировать"),"edit-copy",QStyle::SP_FileIcon,QKeySequence::Copy,[this]{transfer(false);});
 add(edit,tr("Вырезать"),"edit-cut",QStyle::SP_FileIcon,QKeySequence::Cut,[this]{transfer(true);});
 add(edit,tr("Вставить"),"edit-paste",QStyle::SP_DialogApplyButton,QKeySequence::Paste,[this]{paste();});
 add(edit,tr("Переименовать"),"edit-rename",QStyle::SP_FileIcon,QKeySequence(Qt::Key_F2),[this]{rename();});
 add(edit,tr("Удалить"),"edit-delete",QStyle::SP_TrashIcon,QKeySequence::Delete,[this]{remove();});
 add(file,tr("Анализ образа NTFS"),"drive-harddisk",QStyle::SP_DriveHDIcon,QKeySequence(),[this]{inspect();});
 display->addAction(tr("Скрытые файлы"),this,[this]{model->setFilter(model->filter()^QDir::Hidden);});
 // Дополнительная панель просмотра и навигации.
 auto *second=new QTreeView(ui->splitter);second->setModel(model);second->setRootIndex(model->index(QDir::homePath()));second->hide();
 display->addAction(tr("Вторая панель"),this,[second]{second->setVisible(second->isHidden());});
 connect(second,&QTreeView::doubleClicked,this,[this,second](const QModelIndex &i){if(model->isDir(i))second->setRootIndex(i);else QDesktopServices::openUrl(QUrl::fromLocalFile(model->filePath(i)));});
 display->addAction(tr("Каталог второй панели"),this,[this,second]{navigate(model->filePath(second->rootIndex()));});
 display->addAction(tr("Предпросмотр"),this,[this]{auto l=selection();if(l.size()!=1)return;QFile f(l.first());if(!f.open(QIODevice::ReadOnly))return;QDialog d(this);auto *layout=new QVBoxLayout(&d);auto *label=new QLabel;QImageReader reader(l.first());auto size=reader.size();if(size.isValid()&&size.width()<20000&&size.height()<20000){reader.setScaledSize(size.scaled(640,480,Qt::KeepAspectRatio));label->setPixmap(QPixmap::fromImage(reader.read()));layout->addWidget(label);}else{delete label;auto *text=new QPlainTextEdit(QString::fromUtf8(f.read(65536)));text->setReadOnly(true);layout->addWidget(text);}d.resize(700,500);d.exec();});
 display->addAction(tr("Поиск"),this,[this]{bool ok;auto pattern=QInputDialog::getText(this,tr("Поиск"),tr("Маска имени"),QLineEdit::Normal,"*",&ok);if(!ok||pattern.isEmpty())return;QDialog d(this);auto *layout=new QVBoxLayout(&d);auto *list=new QListWidget;layout->addWidget(list);auto root=path(); auto stop=std::make_shared<std::atomic_bool>(false); QProgressDialog progress(tr("Поиск"),tr("Отмена"),0,0,this); progress.setWindowModality(Qt::WindowModal); QFutureWatcher<QStringList> watcher; QEventLoop loop; connect(&progress,&QProgressDialog::canceled,this,[stop]{stop->store(true);}); connect(&watcher,&QFutureWatcher<QStringList>::finished,&loop,&QEventLoop::quit); watcher.setFuture(QtConcurrent::run([root,pattern,stop]{QStringList found; QDirIterator it(root,QStringList{pattern},QDir::Files|QDir::Dirs|QDir::NoDotAndDotDot,QDirIterator::Subdirectories); while(!stop->load()&&found.size()<10000&&it.hasNext())found<<it.next();return found;})); progress.show(); if(!watcher.isFinished())loop.exec(); progress.close(); list->addItems(watcher.result());connect(list,&QListWidget::itemDoubleClicked,&d,[this,&d](QListWidgetItem *i){auto p=i->text();navigate(QFileInfo(p).isDir()?p:QFileInfo(p).absolutePath());d.accept();});d.resize(700,500);d.exec();});
 display->addAction(tr("Краткий список"),this,[this]{if(view())for(int i=1;i<model->columnCount();++i)view()->hideColumn(i);});
 display->addAction(tr("Подробный список"),this,[this]{if(view())for(int i=1;i<model->columnCount();++i)view()->showColumn(i);});
 for(const auto &p:QStringList{QDir::homePath(),QStandardPaths::writableLocation(QStandardPaths::DesktopLocation),QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)}) if(!p.isEmpty()){auto *i=new QListWidgetItem(QIcon::fromTheme("folder",style()->standardIcon(QStyle::SP_DirIcon)),p,ui->places);i->setData(Qt::UserRole,p);}
 for(const auto &s:QStorageInfo::mountedVolumes()) if(s.isValid()&&s.isReady()){auto *i=new QListWidgetItem(QIcon::fromTheme("drive-harddisk",style()->standardIcon(QStyle::SP_DriveHDIcon)),s.rootPath()+" ["+QString::fromLatin1(s.fileSystemType())+"]",ui->places);i->setData(Qt::UserRole,s.rootPath());}
 connect(ui->places,&QListWidget::itemClicked,this,[this](QListWidgetItem *i){navigate(i->data(Qt::UserRole).toString());});
 connect(ui->address,&QLineEdit::returnPressed,this,[this]{navigate(ui->address->text());});
 connect(ui->tabs,&QTabWidget::currentChanged,this,[this]{refreshAddress();});
 connect(ui->tabs,&QTabWidget::tabCloseRequested,this,[this](int i){if(ui->tabs->count()>1){auto *w=qobject_cast<QTreeView*>(ui->tabs->widget(i));histories.remove(w);ui->tabs->removeTab(i);w->deleteLater();}});
 QSettings settings; restoreGeometry(settings.value("geometry").toByteArray()); tab(settings.value("path",QDir::homePath()).toString());
}
MainWindow::~MainWindow(){QSettings s;s.setValue("geometry",saveGeometry());s.setValue("path",path());delete ui;}
QTreeView *MainWindow::view() const{return qobject_cast<QTreeView*>(ui->tabs->currentWidget());}
QString MainWindow::path() const{return view()?model->filePath(view()->rootIndex()):QDir::homePath();}
void MainWindow::tab(const QString &p){auto *v=new QTreeView;v->setModel(model);v->setDragEnabled(true);v->setContextMenuPolicy(Qt::CustomContextMenu);connect(v,&QWidget::customContextMenuRequested,this,[this,v](QPoint p){QMenu m; m.addAction(tr("Копировать"),this,[this]{transfer(false);});m.addAction(tr("Вставить"),this,[this]{paste();});m.addAction(tr("Переименовать"),this,[this]{rename();});m.addAction(tr("Удалить"),this,[this]{remove();});m.exec(v->viewport()->mapToGlobal(p));});v->setRootIsDecorated(false);v->setItemsExpandable(false);v->setSelectionMode(QAbstractItemView::ExtendedSelection);v->setSelectionBehavior(QAbstractItemView::SelectRows);v->setSortingEnabled(true);v->setColumnWidth(0,350);ui->tabs->addTab(v,tr("Папка"));ui->tabs->setCurrentWidget(v);connect(v,&QTreeView::doubleClicked,this,[this](const QModelIndex &i){auto f=model->fileInfo(i);if(f.isDir())navigate(f.absoluteFilePath());else QDesktopServices::openUrl(QUrl::fromLocalFile(f.absoluteFilePath()));});navigate(QFileInfo(p).isDir()?p:QDir::homePath());}
void MainWindow::navigate(const QString &p,bool record){if(!view())return;QFileInfo f(p);if(!f.isDir()){QMessageBox::warning(this,tr("Ошибка"),tr("Каталог недоступен"));return;}QString a=f.absoluteFilePath();auto idx=model->index(a);if(!idx.isValid())return;view()->setRootIndex(idx);auto &h=histories[view()];if(record&&(h.pos<0||h.paths.value(h.pos)!=a)){while(h.paths.size()>h.pos+1)h.paths.removeLast();h.paths.append(a);h.pos=h.paths.size()-1;}refreshAddress();}
void MainWindow::history(int delta){if(!view())return;auto &h=histories[view()];int n=h.pos+delta;if(n>=0&&n<h.paths.size()&&QFileInfo(h.paths[n]).isDir()){h.pos=n;navigate(h.paths[n],false);}}
void MainWindow::refreshAddress(){if(!view())return;ui->address->setText(path());ui->tabs->setTabText(ui->tabs->currentIndex(),QDir(path()).dirName().isEmpty()?path():QDir(path()).dirName());QStorageInfo s(path());statusBar()->showMessage(tr("Свободно: %1 MiB").arg(s.bytesAvailable()/1048576));}
QStringList MainWindow::selection() const{QStringList r;if(view())for(const auto &i:view()->selectionModel()->selectedRows())r<<model->filePath(i);return r;}
void MainWindow::transfer(bool c){clipboard=selection();cut=c;auto *m=new QMimeData;QList<QUrl> urls;for(const auto &p:clipboard)urls<<QUrl::fromLocalFile(p);m->setUrls(urls);QApplication::clipboard()->setMimeData(m);}
void MainWindow::paste(){QStringList sources;auto *m=QApplication::clipboard()->mimeData();if(m)for(const auto &u:m->urls())if(u.isLocalFile())sources<<u.toLocalFile();bool move=cut&&sources==clipboard;auto destPath=path();cut=false;auto cancel=std::make_shared<std::atomic_bool>(false);QProgressDialog progress(tr("Файловая операция"),tr("Отмена"),0,0,this);progress.setWindowModality(Qt::WindowModal);progress.setMinimumDuration(0);QFutureWatcher<QStringList> watcher;QEventLoop loop;connect(&progress,&QProgressDialog::canceled,this,[cancel]{cancel->store(true);});connect(&watcher,&QFutureWatcher<QStringList>::finished,&loop,&QEventLoop::quit);watcher.setFuture(QtConcurrent::run([sources,move,destPath,cancel]{QStringList failed;for(const auto &s:sources){if(cancel->load()){failed<<s;continue;}QFileInfo f(s);QString t=QDir(destPath).filePath(f.fileName());QString dest=QDir(destPath).canonicalPath(),src=f.canonicalFilePath();if(src.isEmpty()||dest.isEmpty()||dest==src||dest.startsWith(src+"/",Qt::CaseInsensitive)||QFileInfo::exists(t)||QFileInfo(t).isSymLink()){failed<<s;continue;}if(!(move?QDir().rename(s,t):copyEntry(s,t,*cancel)))failed<<s;}return failed;}));progress.show();if(!watcher.isFinished())loop.exec();progress.close();auto failed=watcher.result();if(!failed.isEmpty())QMessageBox::warning(this,tr("Ошибка"),tr("Не завершены операции; частичные каталоги могут остаться:\n")+failed.join('\n'));}

void MainWindow::remove(){auto list=selection();if(list.isEmpty()||QMessageBox::question(this,tr("Удаление"),tr("Безвозвратно удалить выбранные объекты (%1)?").arg(list.size()))!=QMessageBox::Yes)return;for(const auto &p:list){QFileInfo f(p);bool ok=f.isDir()&&!f.isSymLink()?QDir(p).removeRecursively():QFile::remove(p);if(!ok)QMessageBox::warning(this,tr("Ошибка удаления"),p);}}
static bool validName(const QString &n){return !n.isEmpty()&&n!="."&&n!=".."&&!n.contains('/')&&!n.contains('\\')&&!n.contains(':')&&!n.contains(QChar(0));}
void MainWindow::rename(){auto l=selection();if(l.size()!=1)return;QFileInfo f(l.first());bool ok;auto n=QInputDialog::getText(this,tr("Переименование"),tr("Имя"),QLineEdit::Normal,f.fileName(),&ok);if(ok&&validName(n)){auto t=QDir(f.absolutePath()).filePath(n);if(QFileInfo::exists(t)||QFileInfo(t).isSymLink()||!QDir().rename(f.absoluteFilePath(),t))QMessageBox::warning(this,tr("Ошибка"),t);}}
void MainWindow::create(bool dir){bool ok;auto n=QInputDialog::getText(this,tr("Создание"),tr("Имя"),QLineEdit::Normal,{},&ok);if(!ok||!validName(n))return;auto p=QDir(path()).filePath(n);QFile f(p);if(!(dir?QDir().mkdir(p):f.open(QIODevice::WriteOnly|QIODevice::NewOnly)))QMessageBox::warning(this,tr("Ошибка"),p);}
void MainWindow::inspect(){auto p=QFileDialog::getOpenFileName(this,tr("Образ раздела NTFS"));if(p.isEmpty())return;QFile f(p);NtfsBoot b;QString e;if(!QFileInfo(p).isFile()||!f.open(QIODevice::ReadOnly)||!NtfsBoot::read(f,b,e)){QMessageBox::warning(this,tr("NTFS"),e.isEmpty()?f.errorString():e);return;}QMessageBox::information(this,tr("NTFS: только чтение"),tr("Сектор: %1\nКластер: %2\nСекторов: %3\nMFT LCN: %4\nMFTMirr LCN: %5\nЗапись MFT: %6").arg(b.sector).arg(b.cluster).arg(b.sectors).arg(b.mft).arg(b.mirror).arg(b.record));NtfsQtVolume core; QList<NtfsEntry> entries;const bool coreReady=core.open(p)&&core.list(entries);if(!coreReady&&!ntfsList(f,b,entries,e)){QMessageBox::warning(this,tr("NTFS"),e);return;}QDialog dialog(this);auto *layout=new QVBoxLayout(&dialog);auto *list=new QTreeWidget;list->setHeaderLabels({tr("Имя"),tr("MFT"),tr("Родитель")});layout->addWidget(list);for(const auto &entry:entries){auto *item=new QTreeWidgetItem(list,{entry.name,QString::number(entry.index),QString::number(entry.parent)});item->setData(0,Qt::UserRole,QVariant::fromValue(entry.index));item->setData(0,Qt::UserRole+1,entry.directory);}auto *button=new QPushButton(tr("Извлечь файл"));layout->addWidget(button);connect(button,&QPushButton::clicked,&dialog,[&]{auto *item=list->currentItem();if(!item||item->data(0,Qt::UserRole+1).toBool())return;auto dest=QFileDialog::getSaveFileName(&dialog,tr("Извлечь файл"));if(dest.isEmpty())return;if(QFileInfo(dest).exists()||QFileInfo(dest).isSymLink()){QMessageBox::warning(&dialog,tr("NTFS"),tr("Выберите новый файл"));return;}QSaveFile out(dest);out.setDirectWriteFallback(false);if(!out.open(QIODevice::WriteOnly)||!(coreReady?core.extract(item->data(0,Qt::UserRole).toULongLong(),QString(),out):ntfsExtract(f,b,item->data(0,Qt::UserRole).toULongLong(),out,e))||!out.commit()){out.cancelWriting();QMessageBox::warning(&dialog,tr("NTFS"),e.isEmpty()?out.errorString():e);}});dialog.resize(800,500);dialog.exec();}
