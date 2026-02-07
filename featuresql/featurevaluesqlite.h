#ifndef FEATUREVALUESQLITE_H
#define FEATUREVALUESQLITE_H

#include <QDebug>
#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QThread>
#include <QReadWriteLock>
#include <QMutex>
#include <QMap>
#include "../../../include/camera/camera.h"
#include "../../../include/face/face_recognizer.h"


using namespace telpo;

#define USERIDANDIMAGECODESTR   "userIdAndImageCode"
#define FEATUREVALUESTR         "featureValue"

class FeatureValueSqlite : public QObject
{
    Q_OBJECT

public:
    explicit FeatureValueSqlite(const QString table, QObject *parent = nullptr);
    ~FeatureValueSqlite();
    int GetFeatureRAMNum();
    int getFeatureValueNumber();                                // 返回特征值的数量
    QMutex mutex;
    bool IsDealingImg();    
    QMap<QString, QByteArray> map;                              //加载数据库人脸特征值缓存  map.count():总数
    void SetImgFaceEngine(std::shared_ptr<FaceEngine> ptr);
    QString sendFeature(const QString);                //提取照片特征值到数据库


public slots:
    void GetFeatureToDBSlot(const QString path);                //提取照片特征值到数据库
    void deleteDBDatqOfUser(QString);                           //删除指定用户的特征值数据
    void openFeatureDB();                                       // 打开数据库  # 想使用数据库前，必须先调用本函数 #
    void closeFeatureDB();                                      // 关闭数据库 # 需要马上关闭数据库 #
    void ClearFeatureRAMSlot();                                 //清空数据库缓存
    void GetFeatureStrSlot(QString user_id, QByteArray feature_value);//接收照片特征值到数据库
    void GetThreadMsgSlot();                                    //打印线程号

private:
    QString table_name;
    QString table_path;
    QSqlDatabase *featureValueDatabase;
    std::shared_ptr<FaceEngine> imgFaceEngine_;
    int ram_face_num;
    QMutex work_mutex;
    bool is_work;                                               //
    QString ExtractImgFeature(QImage &photo,FaceFeature &faceFeature);
    bool createDBTableForFeature();                             // 创建数据表保存特征值
    bool insertDBDataForFeature(const QString, QByteArray &);   // 插入特征值数据
    void GetDBDataToRAM();
    int getFeatureValue();                                      // 获取指定位置的特征值
};

#endif // FEATUREVALUESQLITE_H
