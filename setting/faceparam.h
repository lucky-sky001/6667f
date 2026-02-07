#ifndef FACEPARAM_H
#define FACEPARAM_H

#include <QWidget>

namespace Ui {
class FaceParam;
}

class FaceParam : public QWidget
{
    Q_OBJECT

public:
    explicit FaceParam(QWidget *parent = nullptr);
    ~FaceParam();
    void SetFaceSize(int index);
    void SetFace(int index);
	void SetLiveSwitch(bool live);
    void SetSavedFaces(int num);
    bool GetLivnessStatus();
    void SetTraffic(const int passDirection);
protected:
    void resizeEvent(QResizeEvent *);

signals:
    void FaceCmpParamSign(const int);   //人脸阈值
    void FaceRatioSign(const int);      //人脸占比
    void signal_back_face();            //页面返回
    void LivenessChangeSign(const bool);
    void mqttClearFeatureRAMSign();
    void AddNewFacePhotoForVisitor(const QString);  // 发送新增人脸信号

public slots:
    void SetTrafficSlot(const QString item);

private slots:
    void SlotSliderChanged_face(int value);

//    void on_slider_lifeDectect_valueChanged(int value);

    void SlotSliderChanged_faceSize(int value);

    void SlotClickBack();

    void ChangedLivenessSlot(const bool checked);

    void LoadFaceSlot();
    void ClearFaceSlot();
    void checkoutHRSlot();
    void checkoutMVSlot();



private:
    Ui::FaceParam *ui;
    bool initFromDB();
    void saveAll();
};

#endif // FACEPARAM_H
