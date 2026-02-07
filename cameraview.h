#pragma once

#include <QTouchEvent>
#include <QGraphicsView>
#include <memory>
#include <thread>
#include "camera.h"
#include "renderer.h"
#include "featuresql/facerectitem.h"
#include "featuresql/featurevaluesqlite.h"
#include "../include/face/face_recognizer.h"
#include "face/commonconfig.h"
#ifdef FACE_ENGINE_MV
#include "../include/face/minivision/face_options.h"
#endif

using namespace telpo;

#define MASTERTABLE            "masterTable"
#define VISITERTABLE           "visiterTable"
//#define PAINT_FOREHEAD

#define SENSITVITY          20                                      //识别人脸灵敏度
#define CMPFACESCORE       0.8f                                    //人脸阈值
#define FACERATIO          0.18f                                   //人脸屏占比
#define FOREHEAD_OFFSET    5     
const QString img_dir_path = "/userdata/Image/face";	            //人脸存放文件夹路径

enum DiscernStatus{ INIT = 1,DOING = 2,SUCCESS = 3,FAIL = 4,CLOSE = 5};	//识别状态
enum Identity_type{MASTER=0x00,VISITER=0x01};

#ifndef IMGDATA
#define IMGDATA
struct ImgData
{
    uint8_t *data;
    int width;
    int height;
};
#endif

struct ExtractedInfo
{
    DiscernStatus discern_status_e;                             //识别状态
    QString img_path;                                           //保存的照片路径
    QString user_id;                                            //获取到的照片id
    float score;                                                //匹配的分数值
    QString imageCode;
    char identity;
};
Q_DECLARE_METATYPE(ExtractedInfo);

class CameraView : public QGraphicsView, FaceRecognizer::Delegate
{
	Q_OBJECT
public:
	explicit CameraView(QWidget *parent = nullptr);
	~CameraView() override;
    bool visible;
    void OpenFeatureExtracted(bool open);                       
    void SetCameraImg(ImgData *buf);
    bool IsPackImgFinish();
    void SetLastResult();
    void SetFaceScore(const float index);
    void SetFaceRatio(const float index);
    int GetFaceScore();
    int GetFaceRatio();
    void SetImgFeature(FeatureValueSqlite * master_ptr,FeatureValueSqlite * visiter_ptr);
    void SetFrameSize(const bool is_open,const int x,const int y,const int w,const int h);

    FeatureValueSqlite	*master_feature;	//提取照片特征值
	QThread master_feature_thread;
	FeatureValueSqlite	*visiter_feature;	//提取照片特征值
	QThread visiter_feature_thread;

signals:
	void FaceResultSignal(bool res);      
    void IdentifyResultSignal(QVariant info);
    void BeCloseSignal();
    void ForeheadSignal(const int,const int,const int,const int);

public slots:
    void NextCameraImgSlot();
    void SetLivenessSlot(const bool is_on);

protected:
    void onFaceDetected(const VideoFrame &frame, const FaceResult& result) override;
    void onFaceFeatureExtracted(const FaceEngine& engine,
                                const VideoFrame& frame,
                                const FaceResult& result) override;
    bool onFaceRecognitionFilter(const FaceResult &result) override;
    void onFaceLeave() ;                            //人脸离开
    void onFaceEnter() ;                            //人脸进入
    


private:
    void initCamera(Camera& camera, bool isInfrared = false);
    Camera::Parameters getCameraParameters(bool isInfrared = false);
    void startCamera();
    void stopCamera();
    bool CheckFeature(const FaceEngine& engine,const FaceFeature& video_feature,FeatureValueSqlite *sqlite,const char feature_type);
    void GetForehead(const telpo::Rect &face_ret,telpo::Rect &forehead_ret);
    bool IsWithinRio();
    void ForeheadMapTemp();
    void SqliteInit();

private:
    FaceRectItem* faceRectItem_;
    telpo::Rect screenRect_;
    std::unique_ptr<FaceRecognizer> faceRecognizer_;
    std::unique_ptr<FaceVideoRenderer> renderer_;
    std::unique_ptr<Camera> rgbCamera_;
    std::shared_ptr<FaceEngine> imgFaceEngine_;
    QGraphicsScene *scene;
    bool last_result;
    ExtractedInfo extracted_info_s;
    bool nex_camera;
    bool pack_img_finish;
    bool is_show_half_ad;
    ImgData *img_data;
    float cmp_face_score;
    float face_ratio;
    float face_ratio_min;
    QRect window_rect;
    FeatureValueSqlite *master_feature_sqlite;
    FeatureValueSqlite *visiter_feature_sqlite;
    bool last_result_is_fail;
    std::thread camera_dog_thread;
    int forehead_l,forehead_t,forehead_r,forehead_b;
    int rio_l,rio_t,rio_r,rio_b;
    bool is_open_tem;
    std::shared_ptr<telpo::Rect> forehead_rect;

#ifndef FACE_ENGINE_MV
    telpo::FaceEngine::SharedPreferences liveness_params;
#endif

#ifdef USE_IR_CAMERA
    std::unique_ptr<Camera> irCamera_;
#endif
};
