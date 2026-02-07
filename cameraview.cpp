#include "cameraview.h"
#include <QtWidgets>
#include <QtCore/QFileSystemWatcher>
#include <iostream>
#include <QFile>
#include <QDir>
#include <QImage>
#include <QStringList>
#include <QDebug>
#include "sys/time.h"
#include <stdio.h>
#include <stdlib.h>
#include <mutex>
#include <condition_variable>


using namespace telpo;

#ifdef FACE_ENGINE_JD
 #define CAMERA_WIDTH 640
 #define CAMERA_HEIGHT 360
 #define CAMERA_FORMAT ImageFormat::RGB888 
#else 
 #define CAMERA_WIDTH 1280
 #define CAMERA_HEIGHT 720
 #define CAMERA_FORMAT ImageFormat::NV12
#endif
#define CAMERA_IR_ROTATION ROTATION_270 // TODO: 适配IR摄像头

#define NEXT_RECOGNIZE_TIME 2000

QMutex identi_mutex;
static int camCnt = 0;//luyq add 20201217

//获取当前时间(ms)
long getCurrentTime()  
{  
   struct timeval tv;  
   gettimeofday(&tv,NULL);  
   return tv.tv_sec * 1000 + tv.tv_usec / 1000;  
}  

#ifdef FACE_ENGINE_MV
CameraView::CameraView(QWidget *parent) : QGraphicsView(parent), master_feature(nullptr),visiter_feature(nullptr) {
#else
CameraView::CameraView(QWidget *parent) : QGraphicsView(parent) {
#endif
    setStyleSheet("background: transparent");
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    //新增注释
    //setAttribute(Qt::WA_AcceptTouchEvents, true);
    // 【修改 2】 新增下面这行，让鼠标/点击事件“穿透”摄像头画面，传递给底下的按钮
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    window_rect = QApplication::desktop()->availableGeometry();

#ifdef FACE_ENGINE_MV
    faceRecognizer_ = FaceRecognizer::create(this);
#else
	auto params = std::make_shared<FaceEngine::Preferences>();
	liveness_params = params;
    params->liveness = true;
	params->mask = true;
    faceRecognizer_ = FaceRecognizer::create(this, params);
#endif

	SqliteInit();
	forehead_rect = std::make_shared<telpo::Rect>();

    faceRectItem_ = new FaceRectItem(window_rect);
    screenRect_.set(window_rect.left(), window_rect.top(), window_rect.width(), window_rect.height());

    scene = new QGraphicsScene(this);
    scene->setItemIndexMethod(QGraphicsScene::NoIndex);
    scene->addItem(faceRectItem_);
    scene->setSceneRect(scene->itemsBoundingRect());
    setScene(scene);

    rgbCamera_ = Camera::open(Camera::RGB);
    initCamera(*rgbCamera_);
#ifdef USE_IR_CAMERA
    irCamera_ = Camera::open(Camera::IR);
    initCamera(*irCamera_, true);
#endif
    extracted_info_s.discern_status_e = INIT;
	extracted_info_s.img_path = "";
	extracted_info_s.user_id = "";
	extracted_info_s.imageCode = "";
	extracted_info_s.score = 0;
	visible = false;
	last_result = false;
	nex_camera = true;
	pack_img_finish = true;
	img_data = NULL;
	master_feature_sqlite = NULL;
	visiter_feature_sqlite = NULL;
	cmp_face_score = CMPFACESCORE;
	face_ratio = FACERATIO;
	face_ratio_min = FACERATIO;
	last_result_is_fail = false;
	is_show_half_ad = false;

    startCamera();

	camera_dog_thread = std::thread([this]{			//检测摄像头是否挂掉线程
		std::this_thread::sleep_for(std::chrono::seconds(1));
		static int errorCount = 0;
		static bool is_first_in = true;
		if(is_first_in)
		{
			qDebug() <<"CameraView::camera_dog_thread(): thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
			is_first_in = false;
		}
		pthread_setname_np(pthread_self(), "camera_dog");
		while(1) {
			std::this_thread::sleep_for(std::chrono::seconds(1));
			int fps = rgbCamera_->resetCurrentFps();
			if(!fps && ++errorCount > 5)
			{
				qDebug() << "camera error,now reboot the app";
				char cmd[100];
				strcpy(cmd,"killall -9 faceapp");
				system(cmd);
			}
		}
	});
}

CameraView::~CameraView(){
	master_feature_thread.quit();
	master_feature_thread.wait();
	visiter_feature_thread.quit();
	visiter_feature_thread.wait();
}

void CameraView::SqliteInit()
{
#ifndef FACE_ENGINE_MV
	imgFaceEngine_ = FaceEngine::create();
#endif
	master_feature = new FeatureValueSqlite(MASTERTABLE);
	master_feature->moveToThread(&master_feature_thread);
	master_feature->setObjectName("face_feature");
	connect(&master_feature_thread, &QThread::finished, master_feature, &QObject::deleteLater);
#ifdef FACE_ENGINE_MV
    master_feature->SetImgFaceEngine(std::shared_ptr<FaceEngine>(faceRecognizer_->getImageEngine()));
	// master_feature->SetImgFaceEngine(faceRecognizer_->getImageEngine());
#else
	master_feature->SetImgFaceEngine(imgFaceEngine_);
#endif
    master_feature_thread.start();
	
	visiter_feature = new FeatureValueSqlite(VISITERTABLE);
	visiter_feature->moveToThread(&visiter_feature_thread);
	visiter_feature->setObjectName("face_feature");
	connect(&visiter_feature_thread, &QThread::finished, visiter_feature, &QObject::deleteLater);
#ifdef FACE_ENGINE_MV
    visiter_feature->SetImgFaceEngine(std::shared_ptr<FaceEngine>(faceRecognizer_->getImageEngine()));
#else
	visiter_feature->SetImgFaceEngine(imgFaceEngine_);
#endif
    visiter_feature_thread.start();
	
}

void CameraView::onFaceLeave()
{
    renderer_->setFaceRect(nullptr);
	emit FaceResultSignal(false);
}

void CameraView::onFaceEnter()
{
	emit FaceResultSignal(true);
}

void CameraView::onFaceDetected(const VideoFrame &frame, const FaceResult& result) {
    using namespace telpo;
	// int fps = rgbCamera_->retCurrentFps();
	
	// printf("---------------------------------------fps==%d ------------------------------\n",fps);
    if(!visible)
	{
		return;
	}
	static std::chrono::steady_clock::time_point lastInTime;
	static int in_count  = 0;
	static bool is_first_in = true;
	
	if(is_first_in)
	{
		pthread_setname_np(pthread_self(), "face_detect");
		qDebug() <<"CameraView::onFaceDetected(): thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
		is_first_in = false;
	}
	
	if (std::chrono::steady_clock::now() - lastInTime < std::chrono::seconds (1)) {
		in_count ++;
		in_count = in_count % SENSITVITY;
	}else {
		in_count = 0;
	}
	lastInTime = std::chrono::steady_clock::now();

    if (result && frame) {
        auto rect = std::make_shared<telpo::Rect>();

        result->getMaxFace()->rect.map(Rect(0, 0, frame->width(), frame->height()),
            screenRect_, *rect, ROTATION_0); 

   // ================== 【手动校准位置】 ==================
        
        // 【水平校准】：如果框偏左，就填正数（向右移）；如果偏右，填负数。
        // 根据您的照片，左边空隙很大，建议先试 150 或 200
        int offset_x = 80; 

        // 【垂直校准】：之前计算的居中偏移量 (1600-1280)/2 = 160
        // 如果觉得框位置刚好，就不用改；如果觉得偏上/偏下，微调这个数
        int offset_y = 0; 

        // 应用偏移
        rect->left   += offset_x;
        rect->right  += offset_x;
        rect->top    += offset_y;
        rect->bottom += offset_y;

        // ====================================================
            

		int face_w = rect->right - rect->left;
		static std::chrono::steady_clock::time_point lastRingTime;

		GetForehead(*rect,*forehead_rect);

		face_ratio = (float) face_w/(float)window_rect.width();
		#ifndef PAINT_FOREHEAD
			
			if(face_ratio >= face_ratio_min)
			{			
				renderer_->setFaceRect(std::move(rect));
			}else if(face_ratio >= 0.15){
				if (std::chrono::steady_clock::now() - lastRingTime > std::chrono::seconds(5))
				{
					emit BeCloseSignal();
					lastRingTime = std::chrono::steady_clock::now();
				}
				renderer_->setFaceRect(nullptr);
			}
			
			
		#else
			renderer_->setFaceRect(forehead_rect);	
		#endif
		
		if(!last_result && in_count == SENSITVITY - 1)
		{
			emit FaceResultSignal(true);
			last_result = true;
			in_count = 0;
			is_show_half_ad = true;
		}	
    } else {
        renderer_->setFaceRect(nullptr);
		emit FaceResultSignal(false);	
		last_result_is_fail = false;
		last_result = false;
		is_show_half_ad = false;
    }
}

void CameraView::SetLastResult()
{
	last_result = false;
}

void CameraView::OpenFeatureExtracted(bool open)
{
	if(open)
	{
		extracted_info_s.discern_status_e = INIT;
	}else {
		extracted_info_s.discern_status_e = CLOSE;
	}
}

void CameraView::onFaceFeatureExtracted(const FaceEngine& engine,
                                        const VideoFrame& frame,
                                        const FaceResult& result) {																																					
    if(!frame || !result || !result->getMaxFace() || !result->getMaxFace()->feature){
        return;
    } 
	if(!visible || extracted_info_s.discern_status_e != INIT || face_ratio < face_ratio_min 
	|| master_feature_sqlite == NULL || visiter_feature_sqlite == NULL || !is_show_half_ad){
		return;
	}
	if(is_open_tem && !IsWithinRio()){
		return;
	}

	static int time_interval = NEXT_RECOGNIZE_TIME;
	static std::chrono::steady_clock::time_point lastRecognizeTime;
	static bool is_first_in = true;
	
	if(is_first_in)
	{
		pthread_setname_np(pthread_self(), "feature_extract");
		qDebug() <<"CameraView::onFaceFeatureExtracted(): thread_address="<< QThread::currentThread() <<"thread_id="<< QThread::currentThreadId();
		is_first_in = false;
	}
	
	if (std::chrono::steady_clock::now() - lastRecognizeTime > std::chrono::milliseconds (time_interval)) {
		identi_mutex.lock();						//加锁

		long start_time = getCurrentTime(); 
		// QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch() / 1000);
		// QString photoname = "/userdata/Image/camera/"+timestamp+".jpg";
		extracted_info_s.discern_status_e = FAIL;
		extracted_info_s.img_path = "/userdata/Image/camera/stranger.jpg";//photoname;//
		extracted_info_s.imageCode = "0";
		extracted_info_s.user_id = "";
		extracted_info_s.score = 0;

		if(!CheckFeature(engine,result->getMaxFace()->feature,master_feature_sqlite,MASTER))	//先遍历业主
		{
			CheckFeature(engine,result->getMaxFace()->feature,visiter_feature_sqlite,VISITER);	//再遍历访客
		}

		auto img = frame->copy(0, 160, 720,960,telpo::RGB888);
		QImage image(img->data(), img->width(), img->height(),QImage::Format_RGB888);
		image.save(extracted_info_s.img_path);
		
		if(is_open_tem)
		{
			ForeheadMapTemp();
		}
		
		QVariant DataVar;
		DataVar.setValue(extracted_info_s);
		if(FAIL == extracted_info_s.discern_status_e)			//识别失败
		{
			if(!last_result_is_fail)
			{
				time_interval = 500;
				last_result_is_fail = true;
			}else{
				time_interval = 2000;
				emit IdentifyResultSignal(DataVar);
				last_result_is_fail = false;
			}
		}else{													//识别成功
			time_interval = 2000;
			emit IdentifyResultSignal(DataVar);
			last_result_is_fail = false;
		}

		extracted_info_s.discern_status_e = INIT;

		identi_mutex.unlock();						//解锁
		lastRecognizeTime = std::chrono::steady_clock::now();
	}
}
bool CameraView::onFaceRecognitionFilter(const FaceResult &result) {
    return true;
}

void CameraView::initCamera(Camera &camera, bool isInfrared) {
    camera.setParameters(getCameraParameters(isInfrared));
    if (isInfrared) {
        camera.setPreviewCallback([this](VideoFrame&& frame) {
            faceRecognizer_->putInfraredFrame(frame);
        });
    } else {
        int cxDisplay = 900, cyDisplay = 1600;
#ifdef FACE_ENGINE_JD
        std::swap(cxDisplay, cyDisplay);
#endif        
#ifdef DEVICE_F7 
        if (device_.model == Device::F7) {
            std::swap(cxDisplay, cyDisplay);
        }
#endif
        renderer_ = SurfaceRenderer::create<FaceVideoRenderer>(cxDisplay, cyDisplay);
        camera.setPreviewDisplay(renderer_.get());
        camera.setPreviewCallback([this](VideoFrame&& frame) {
		
		
		// if(!get_one_frame){
		// 	auto img = frame->copy(170, 320, frame_width,frame_height);
		// 	//printf("jt...............frame->width=%d,frame->height=%d,frame->size=%d\n",img->width(),img->height(),img->size());
		// 	std::unique_lock<std::mutex> locker(m);
		// 	memcpy(frame_buffer,img->data(),frame_width*frame_height*3/2);
		// 	get_one_frame=1;
		// 	locker.unlock();
		// 	cond.notify_one();
		// 	//cam_count=0;
		// 	//cmcc_webrtc::SleepMs(10);
		// }
	
		//camrgb_inc_fps();
		if(master_feature!= nullptr && !master_feature->IsDealingImg() && visiter_feature!= nullptr && !visiter_feature->IsDealingImg())
			faceRecognizer_->putColourFrame(frame);
        });
    }
}

bool CameraView::IsPackImgFinish()
{
	return pack_img_finish;
}

void CameraView::NextCameraImgSlot()
{
	pack_img_finish = false;
}

void CameraView::SetCameraImg(ImgData  *buf)
{
	img_data = buf;	
	pack_img_finish = false;
}

Camera::Parameters CameraView::getCameraParameters(bool isInfrared) {
	printf("getCameraParameters:%d\n", isInfrared ? CAMERA_IR_ROTATION :ROTATION_90);
#ifdef DEVICE_F7
    return {
        { CAMERA_WIDTH, CAMERA_HEIGHT },
        CAMERA_FORMAT,
        isInfrared ? CAMERA_IR_ROTATION : ROTATION_90,
        ROTATION_0
    };
#else
    return {
        { CAMERA_WIDTH, CAMERA_HEIGHT },
        CAMERA_FORMAT,
        isInfrared ? CAMERA_IR_ROTATION : 
#ifdef FACE_ENGINE_JD
        ROTATION_180,
        ROTATION_90
#else        
        ROTATION_270,
        ROTATION_270
#endif        
    };
#endif
}

void CameraView::startCamera() {
    rgbCamera_->startPreview();
#ifdef USE_IR_CAMERA
    irCamera_->startPreview();
#endif
}

void CameraView::stopCamera() {
    rgbCamera_->stopPreview();
#ifdef USE_IR_CAMERA
    irCamera_->stopPreview();
#endif
}

void CameraView::SetFaceScore(const float index)
{
	if(index < 0)
	{
		cmp_face_score = 0;
	}else if(index > 1){
		cmp_face_score = 1;
	}else{
		cmp_face_score = index;
	}
}

void CameraView::SetFaceRatio(const float index)
{
	if(index < 0)
	{
		face_ratio_min = 0;
	}else if(index > 1){
		face_ratio_min = 1;
	}else{
		face_ratio_min = index;
	}
}

int CameraView::GetFaceScore()
{
	int tmp = cmp_face_score * 100;
	return tmp;
}

int CameraView::GetFaceRatio()
{
	int tmp = face_ratio_min * 100;
	return tmp;
}

void CameraView::SetImgFeature(FeatureValueSqlite * master_ptr,FeatureValueSqlite * visiter_ptr)
{
	master_feature_sqlite = master_ptr;
	visiter_feature_sqlite = visiter_ptr;
}

bool CameraView::CheckFeature(const FaceEngine& engine,const FaceFeature& video_feature,FeatureValueSqlite *sqlite,const char feature_type)
{
	int count = 0;
	bool res = false;
 
	sqlite->mutex.lock();  	
	QMap<QString, QByteArray>::iterator it; //遍历map  
	long start_time = getCurrentTime();  
	
	for( it = sqlite->map.begin(); it != sqlite->map.end(); ++it ) 
	{
		QString img_name;
		count ++;
		FaceFeature img_feature = FaceFeature(it.value().data(), it.value().size());
		if(!img_feature)
		{
			// printf("onFaceFeatureExtracted():img_feature is NULL\n");
			continue;
		}
		auto score = engine.compareFeature(img_feature, video_feature);
        extracted_info_s.score = (float)score;
		// printf("---------------------------------------extracted_info_s.score==%2f ---------------------------cmp_face_score == %2f---\n",extracted_info_s.score,cmp_face_score);
		
		if(extracted_info_s.score > cmp_face_score)				//匹配成功
		{
			// QStringList str_list = it.key().split("_");
			// if (str_list.size() != 2) {
			// 	// printf("onFaceFeatureExtracted():str_list.size() != 2\n");
			// 	continue;
			// }
			res = true;
			extracted_info_s.discern_status_e = SUCCESS;
			extracted_info_s.user_id = it.key();//str_list.at(0);
			extracted_info_s.imageCode = it.key().right(1);//str_list.at(1);
			extracted_info_s.identity = feature_type;
            //秒级时间戳（十位）
            QString timestamp = QString::number(QDateTime::currentMSecsSinceEpoch() / 1000);
			// extracted_info_s.img_path = "/userdata/Image/camera/"+extracted_info_s.user_id +"_"+timestamp+".jpg";
			extracted_info_s.img_path = "/userdata/Image/camera/"+extracted_info_s.user_id +"_"+".jpg";
			qDebug() << "CameraView::onFaceFeatureExtracted: comparing is sucess! the index = " << count <<" in RAM";		
			break;
		}
	}
	long end_time = getCurrentTime();
	// qDebug() <<"Feature count ="<<count<<",use time =" << (end_time-start_time);
	sqlite->mutex.unlock();  
	return res;   						 		
}

void CameraView::SetLivenessSlot(const bool is_on)
{
#ifdef FACE_ENGINE_MV
    auto params = telpo::FaceOptions::get();
	params->liveness = is_on;
#else
	liveness_params->liveness = is_on;
#endif  
}

void CameraView::SetFrameSize(const bool is_open,const int x,const int y,const int w,const int h)
{
	rio_l = x;
	rio_t = y;
	rio_r = x + w;
	rio_b = y + h;
	is_open_tem = is_open;
}

void CameraView::GetForehead(const telpo::Rect &face_ret,telpo::Rect &forehead_ret)
{
	forehead_t = face_ret.top - (face_ret.bottom - face_ret.top)/4;
	forehead_b = face_ret.top + (face_ret.bottom - face_ret.top)/4;
	forehead_r = face_ret.right - (face_ret.right - face_ret.left)/5;
	forehead_l = face_ret.left + (face_ret.right - face_ret.left)/5;

	if(forehead_t<0) { forehead_t=0;}
	if(forehead_t>1280) { forehead_t=1280;}
	if(forehead_b<0) { forehead_b=0;}
	if(forehead_b>1280) { forehead_b=1280;}

	forehead_ret.left = forehead_l;
	forehead_ret.right = forehead_r;
	forehead_ret.top = forehead_t;
	forehead_ret.bottom = forehead_b;
}

bool CameraView::IsWithinRio()
{
	int w = forehead_rect->right - forehead_rect->left + FOREHEAD_OFFSET;
	int h = forehead_rect->bottom - forehead_rect->top + FOREHEAD_OFFSET;

	if(forehead_rect->left > rio_l-w && forehead_rect->right <= rio_r+w 
		&& forehead_rect->top >= rio_t-h && forehead_rect->bottom <= rio_b+h)	//在范围内
	{
		return true;
	}
	return false;
}

void CameraView::ForeheadMapTemp()
{
	int w = rio_r - rio_l;
	int h = rio_b - rio_t;

	int l = (forehead_rect->left - rio_l) * 31 / w;
	int t = (forehead_rect->top - rio_t) * 31 / h;
	int r = (forehead_rect->right - rio_l) * 31 / w;
	int b = (forehead_rect->bottom - rio_t) * 31 / h;

	if(l < 0){l = 0;}
	if(t < 0){t = 0;}
	if(r < 0){r = 0;}
	if(b < 0){b = 0;}

	if(l > 31){l = 31;}
	if(t > 31){t = 31;}
	if(r > 31){r = 31;}
	if(b > 31){b = 31;}

	emit ForeheadSignal(l,t,r,b);
}
