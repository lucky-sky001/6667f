#include "featurevaluesqlite.h"
#include <QImage>
#include <QPixmap>
#include <QFile>
#include <QDir>

FeatureValueSqlite::FeatureValueSqlite(const QString table,QObject *parent) :QObject(parent)
{
    is_work = false;
    table_name = table;
    table_path = "/userdata/Image/feature/"+table_name +".db";
    ram_face_num = 0;
    featureValueDatabase = nullptr;
    // imgFaceEngine_ = FaceEngine::create();					//该引擎用于抽取照片人脸特征码
    imgFaceEngine_ = nullptr;
    GetDBDataToRAM();                                       //加载数据库
}

FeatureValueSqlite::~FeatureValueSqlite()
{
    if (nullptr == featureValueDatabase) {
        QString databaseConnName = featureValueDatabase->connectionName();
        delete featureValueDatabase;
        featureValueDatabase = nullptr;
        QSqlDatabase::removeDatabase(databaseConnName);
    }
}

/**
 * @brief 1.设置数据库信息
 *        2.打开数据库
 */
void FeatureValueSqlite::openFeatureDB()
{
    mutex.lock();
    QString cont_name = table_name + "DBConn"; 
    // if(nullptr == featureValueDatabase)
    // {
        featureValueDatabase = new QSqlDatabase(QSqlDatabase::addDatabase("QSQLITE", cont_name));  // 添加 Sqlite 数据库引擎
        featureValueDatabase->setHostName("F2L");                   // 设置主机名
        featureValueDatabase->setDatabaseName(table_path);          // 设置数据库  # 记得在设备上相应的地方创建 "feature" 目录，否则会创建数据库失败 #
        featureValueDatabase->setUserName("telpoDB");               // 设置用户名
        featureValueDatabase->setPassword("86337898");              // 设置密码
    // }
    
    if (!featureValueDatabase->open()) {  // 打开数据库
        qDebug() << "Error : Failed to connect to"<< table_name <<"feature database!" << featureValueDatabase->lastError();
    }
}

/**
 * @brief 关闭数据库，在使用完数据库之后执行
 */
void FeatureValueSqlite::closeFeatureDB()
{
    if (nullptr == featureValueDatabase) {
        return;
    }

    // 移除数据库连接
    QString databaseConnName = featureValueDatabase->connectionName();

    // 关闭数据库
    featureValueDatabase->close();

    delete featureValueDatabase;
    featureValueDatabase = nullptr;

    QSqlDatabase::removeDatabase(databaseConnName);
    mutex.unlock();
}

/**
 * @brief # 创建数据表保存特征值
 * true:创建成功  false:创建失败(已存在)
 */
bool FeatureValueSqlite::createDBTableForFeature()
{
    openFeatureDB();  // 启动数据库

    QSqlQuery query(*featureValueDatabase);

    // 判断 数据表(table) 是否已经存在
    query.exec(QString("select count(*) from sqlite_master where type='table' and name='%1'")
               .arg(table_name));
    if (query.next()) {
        if (query.value(0).toInt() == 0) {  // 表不存在
            //qDebug() << "feature table" << table_name << "doesn't exist!";
        } else {  // 表存在
            closeFeatureDB();  // 关闭数据库
            return false;
        }
    }

    // 创建数据库表 featureValueTable
    QString createTableSql = QString("create table %1(%2 varchar primary key, %3 varchar)")
                                     .arg(table_name, QString(USERIDANDIMAGECODESTR), QString(FEATUREVALUESTR));
    if (!query.exec(createTableSql)) {
        qDebug() << "create"<< table_name <<"feature table failed!";
    } else {
        qDebug() << table_name << "feature table created successfully!";
        map.clear();        //清空map
        ram_face_num = 0;
    }
    
    closeFeatureDB();   // 关闭数据库
    return true;
}

void FeatureValueSqlite::GetDBDataToRAM()
{
    qDebug() << "Get"<< table_name <<"feature form table to RAM now";
    if(createDBTableForFeature())                           //不存在数据表，创建
    {
        return;
    }
    openFeatureDB();
    ram_face_num = getFeatureValue();
    closeFeatureDB();                                       //关闭数据库 
    qDebug() << "Get"<< table_name <<"feature form table to RAM finish,ram_face_num =" <<ram_face_num;  
}

/**
 * @brief 插入特征值数据
 * 
 * @param QString userIdAndImageCode 由住户的 userId 和图片的 imageCode 组成
 * @param QByteArray featureValueBA 特征值
 * 
 * @return bool # false 表示插入数据失败 # true 表示插入数据成功 #
 */
bool FeatureValueSqlite::insertDBDataForFeature(const QString userIdAndImageCode, QByteArray &featureValueBA)
{
    createDBTableForFeature();
    openFeatureDB();  // 启动数据库
    bool res = false;
    QMap<QString, QByteArray>::iterator it;
    
    QSqlQuery query(*featureValueDatabase);

    // 插入数据
    QString insertDataSql = QString("insert into %1 (%2, %3) values(:user_id, :feature_value)")
                                    .arg(table_name, QString(USERIDANDIMAGECODESTR), QString(FEATUREVALUESTR));
    query.prepare(insertDataSql);
    query.bindValue (":user_id",userIdAndImageCode);
    query.bindValue (":feature_value",featureValueBA);
    if (query.exec()) {
//        closeFeatureDB();  // 关闭数据库
//        lock.unlock();

        it = map.find(userIdAndImageCode);
        if( it != map.end())
        {
            qDebug() << "delete the same user_id from RAM!";
            // printf("delete the same userIdAndImageCode from RAM!\n");
            map.erase(it);
            ram_face_num--;
        }
        map.insert(userIdAndImageCode, featureValueBA);
        ram_face_num++;
        // printf("insert the  userIdAndImageCode to RAM\n");
        res =  true;
        qDebug() << "write the data of user_id ="<< userIdAndImageCode<<"to"<< table_name <<"feature table is successed!";
    } else {
        qDebug() << "inserting the data to"<< table_name <<"feature table is failed!";
        // 插入数据失败，先删除当前数据，然后再插入数据
        QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                        .arg(table_name, QString(USERIDANDIMAGECODESTR), userIdAndImageCode);
        if (query.exec(deleteDataSql)) {
            qDebug() << "deletting"<< table_name <<"feature data from DB is successed!";
            query.prepare(insertDataSql);
            query.bindValue (":user_id",userIdAndImageCode);
            query.bindValue (":feature_value",featureValueBA);

            if (query.exec()) {
//                closeFeatureDB();  // 关闭数据库
//                lock.unlock();
                it = map.find(userIdAndImageCode);
                if( it != map.end())
                {
                    qDebug() << "delete the same userIdAndImageCode from RAM!";
                    // printf("delete the same userIdAndImageCode from RAM!\n");
                    map.erase(it);
                    ram_face_num--;
                }
                map.insert(userIdAndImageCode, featureValueBA);
                ram_face_num++;
                // printf("insert the  userIdAndImageCode to RAM\n");
                res = true;
                qDebug() << "write user_id ="<< userIdAndImageCode<<" data to"<< table_name <<"DB is successed!";
            }
        } 
    }
    closeFeatureDB();  // 关闭数据库
//    lock.unlock();
    return res;
}

/**
 * @brief 返回记录的数目
 * 
 * @return int 记录的数目 # 返回 -1 表示获取不到数据表大小，或数据表不存在 #
 */
int FeatureValueSqlite::getFeatureValueNumber()
{
//    lock.lockForRead();
//    openFeatureDB();  // 启动数据库
    qDebug() << "get feature number now";
    QSqlQuery query(*featureValueDatabase);
    query.exec(QString("select * from %1")
                       .arg(table_name));  // 查询表 featureValueTable
    
    QSqlQueryModel queryModel;
    queryModel.setQuery(query);
    while(queryModel.canFetchMore()) {
        queryModel.fetchMore();
    }
    int FeatureValueNum = queryModel.rowCount();

//    closeFeatureDB();  // 关闭数据库
    qDebug() << "the"<< table_name <<"feature number result = " << FeatureValueNum;
 //   lock.unlock();
    return FeatureValueNum;
}

/**
 * @brief 加载数据库的特征值
 * 返回加载的数量
 */
int FeatureValueSqlite::getFeatureValue()
{
//    lock.lockForRead();
//    openFeatureDB();  // 启动数据库
    QSqlQuery query(*featureValueDatabase);
    query.exec(QString("select * from %1")
                       .arg(table_name));  // 查询表 featureValueTable

    int count = 0;
    QString img_name;
    QByteArray featureArrayBA;
    if (query.isSelect()) {
        while (query.next()) {
            img_name = query.value(0).toString();
            featureArrayBA = query.value(1).toByteArray();
            map.insert(img_name, featureArrayBA);
            count++;
        }
    }
//    closeFeatureDB();  // 关闭数据库
    return count;
}

/**
 * @brief 删除指定用户的特征值数据
 */
void FeatureValueSqlite::deleteDBDatqOfUser(QString userId)
{
 //   lock.lockForWrite();
    openFeatureDB();  // 启动数据库

    QSqlQuery query(*featureValueDatabase);
    query.exec(QString("select * from %1")
                       .arg(table_name));  // 查询表 featureValueTable

    while (query.next()) {
        QString userIdAndImageCode = query.value(0).toString();
        if (userIdAndImageCode.contains(userId)) {
            QSqlQuery delQuery(*featureValueDatabase);
            QString deleteDataSql = QString("delete from %1 where %2 = '%3'")
                                            .arg(table_name, QString(USERIDANDIMAGECODESTR), userIdAndImageCode);

            if (!delQuery.exec(deleteDataSql)) {
                qDebug() << "FeatureValueSqlite::delete userIdAndImageCode = "<< userIdAndImageCode << " from  "<< table_name <<" DB is fail!";
            } else {
                QMap<QString, QByteArray>::iterator it;
                it = map.find(userIdAndImageCode);
                if( it != map.end())
                {
                    qDebug() << "delete userIdAndImageCode ="<< userIdAndImageCode<< "from RAM!";
                    // printf("FeatureValueSqlite::deleteDBDatqOfUser() delete data from DB is successed\n");
                    map.erase(it);
                    ram_face_num--;
                }
                qDebug() << "FeatureValueSqlite::delete userIdAndImageCode ="<< userIdAndImageCode << "from"<< table_name <<" DB is successed!";
            }
        }
    }

    closeFeatureDB();  // 关闭数据库
//    lock.unlock();
}

//清空数据库
void FeatureValueSqlite::ClearFeatureRAMSlot()
{
    mutex.lock();
    QFileInfo fileInfo(table_path);
    if (fileInfo.isFile()) {
        QFile::remove(table_path);    // 删除数据库
        map.clear();
        ram_face_num = 0;
    }
    qDebug() << "Clear the feature from RAM";    
    // printf("FeatureValueSqlite::ClearFeatureRAMSlot()\n"); 
    mutex.unlock();
}

static int getAlignedImage(QImage &photo)
{
	int width = photo.width();
	int height = photo.height();
    if(width > 1080)
    {
        return 0;
    }

	if(((unsigned)width & 3U) == 0 && ((unsigned)height & 3U) == 0)
	{
		return 1;
	}
	int new_width = (int) ((unsigned)width & (unsigned)-4);
	int new_height = (int) ((unsigned)height & (unsigned)-4);
	int x = (width - new_width) /2;
	int y = (height - new_height) /2;
	photo = photo.copy(x,y,new_width,new_height);
    return 1;
}

QString FeatureValueSqlite::ExtractImgFeature(QImage &photo,FaceFeature &faceFeature)
{
    if(nullptr == imgFaceEngine_)
    {
        qDebug() << "nullptr == imgFaceEngine_" ;
        return "error";
    }
	if(!getAlignedImage(photo))
    {
        qDebug() << "The input image pixels don't meet the specification:(w,h) =" << photo.width()<<photo.height();
        return "error";
    }

    photo = photo.rgbSwapped();                             //rgb转bgr

    // printf("[ %s %d ]---------------- photo.format()=%d ------------------------- \n",__func__,__LINE__,photo.format());
	if(photo.format() != QImage::Format_RGB888)
	{
		photo = photo.convertToFormat(QImage::Format_RGB888);		
	}

    // printf("[ %s %d ]---------------- photo.format()=%d ------------------------- \n",__func__,__LINE__,photo.format());
    // printf("[ %s %d ]------------------ telpo::RGB888==%d  ----------------------- \n",__func__,__LINE__,telpo::RGB888);
    try {  // 增加 try catch，捕获扫脸异常，防止程序崩溃

    faceFeature = imgFaceEngine_->extractFeature(photo.constBits(), photo.width(), photo.height(), telpo::BGR888);// telpo::RGB888

	} catch (const FaceException& e)
	{
        // printf("[ %s %d ]----------------------------------------- \n",__func__,__LINE__);
		qDebug() << "FaceException :" << e.what();
        return QString(e.what());
	}
	return "true";
}

QString FeatureValueSqlite::sendFeature(const QString path)
{
    qDebug()<<"sendFeature S";
    QString user_id;
    int userIdStart = path.lastIndexOf("/")+1;
    int userIdEnd = path.lastIndexOf(".");
    if(userIdEnd > userIdStart)
    {
        user_id = path.mid(userIdStart,(userIdEnd-userIdStart));
    }

	QPixmap map;
	if(!map.load(path))										//照片不能正常打开
	{
        qDebug() << "Loading the"<<user_id <<".img failed while getting the feature to DB";
        QFile::remove(path);
		return "patherror";
	}

	QImage img(path);
	FaceFeature img_feature;
    work_mutex.lock();
    is_work = true;
    QString res = ExtractImgFeature(img,img_feature);
    is_work = false;
    work_mutex.unlock();
	if(res!="true")
	{
        printf("[ %s %d ]----------------------------------------- \n",__func__,__LINE__);
        qDebug() << "Extracting the Feature of "<<user_id <<".img failed";
        QFile::remove(path);
		return res;
	}

	QByteArray img_feature_arr((char*)img_feature.data(),img_feature.size());
    insertDBDataForFeature(user_id,img_feature_arr);
    return res;
    // QFile::remove(path);
}

void FeatureValueSqlite::GetFeatureToDBSlot(const QString path)
{

    QString user_id;
    int userIdStart = path.lastIndexOf("/")+1;
    int userIdEnd = path.lastIndexOf(".");
    if(userIdEnd > userIdStart)
    {
        user_id = path.mid(userIdStart,(userIdEnd-userIdStart));
    }

	QPixmap map;
	if(!map.load(path))										//照片不能正常打开
	{
        qDebug() << "Loading the"<<user_id <<".img failed while getting the feature to DB";
        QFile::remove(path);
		return;
	}

	QImage img(path);
	FaceFeature img_feature;
    work_mutex.lock();
    is_work = true;
    QString res = ExtractImgFeature(img,img_feature);
    is_work = false;
    work_mutex.unlock();
	if(res!="true")
	{
        printf("[ %s %d ]----------------------------------------- \n",__func__,__LINE__);
        qDebug() << "Extracting the Feature of "<<user_id <<".img failed";
        QFile::remove(path);
		return;
	}

	QByteArray img_feature_arr((char*)img_feature.data(),img_feature.size());
    insertDBDataForFeature(user_id,img_feature_arr);
    // QFile::remove(path);
}

bool FeatureValueSqlite::IsDealingImg()
{
    bool res;
    work_mutex.lock();
    res = is_work;
    work_mutex.unlock();
    return res;
}

void FeatureValueSqlite::GetFeatureStrSlot(QString user_id, QByteArray feature_value)
{
    printf("[ %s %d ]----- ------------------------------------ \n",__func__,__LINE__);
    insertDBDataForFeature(user_id,feature_value);
}

int FeatureValueSqlite::GetFeatureRAMNum()
{
    return ram_face_num;
}


void FeatureValueSqlite::SetImgFaceEngine(std::shared_ptr<FaceEngine> ptr)
{
    std::shared_ptr<FaceEngine> put(ptr);
    imgFaceEngine_ = ptr;
}

void FeatureValueSqlite::GetThreadMsgSlot()
{
    qDebug() << this <<"thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
}