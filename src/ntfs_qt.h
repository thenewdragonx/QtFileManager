#pragma once
#include "ntfs_volume.h"
#include <QFile>
#include "ntfs.h"
#include <set>
#include <QMutex>
#include <QSaveFile>
class NtfsQtVolume {
 QFile file_; QMutex mutex_; qfm::Volume volume_;
public:
 bool open(const QString& path){volume_=qfm::Volume{};file_.close();file_.setFileName(path);if(!file_.open(QIODevice::ReadOnly))return false;return volume_.open([this](uint64_t p,std::span<uint8_t> b){QMutexLocker lock(&mutex_);return p<=uint64_t(INT64_MAX)&&file_.seek(qint64(p))&&file_.read(reinterpret_cast<char*>(b.data()),qint64(b.size()))==qint64(b.size());});}
 bool list(QList<NtfsEntry>& out)const{
  QList<NtfsEntry> result;std::set<uint64_t> seen;std::vector<uint64_t> pending{5};
  while(!pending.empty()){auto parent=pending.back();pending.pop_back();if(!seen.insert(parent).second)continue;std::vector<qfm::IndexEntry> entries;if(!volume_.directory(parent,entries))return false;
   for(const auto& e:entries){auto id=e.reference&0xffffffffffffULL;if(id==5)continue;if(result.size()>=1000000)return false;result.append(NtfsEntry{quint64(id),quint64(parent),QString::fromStdU16String(e.name),e.directory});if(e.directory&&!seen.contains(id))pending.push_back(id);}
  }out=std::move(result);return true;
 }
 bool extract(uint64_t id,const QString& name,QSaveFile& out)const{return volume_.extract(id,name.toStdU16String(),[&](qfm::Bytes b){return out.write(reinterpret_cast<const char*>(b.data()),qint64(b.size()))==qint64(b.size());});}
};
