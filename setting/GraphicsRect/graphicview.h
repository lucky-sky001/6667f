#ifndef GRAPHICSVIEW_H
#define GRAPHICSVIEW_H

#include "graphicsscene.h"
#include <QGraphicsView>
#include <QPushButton>
#include "../../util/temperature/temperature.h"

class GraphicsView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit GraphicsView(QWidget *parent = 0);
    ~GraphicsView();
    void StartTemperature();
    void StopTemperature();
    GraphicsScene *scene = nullptr;
    int tem_fireware;
    QString tem_service;

signals:
    void signal_back();
    void TemperatureRioSignal(const int x,const int y,const int w,const int h);

private slots:
    void ReturnBtSlot();
    void SaveBtSlot();
    void DefaultBtSlot();

private: 
    QPushButton *return_bt;
    QPushButton *save_bt;
    QPushButton *default_bt;
    Temperature *tem = nullptr;
    bool is_tem;
};

#endif // GRAPHICSVIEW_H
