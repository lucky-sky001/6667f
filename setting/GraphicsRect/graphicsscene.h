#ifndef GRAPHICSSCENE_H
#define GRAPHICSSCENE_H

#include <QGraphicsScene>
#include "GraphicsRect/graphicsrectitem.h"
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>

#define RIO_RANGE_X 126
#define RIO_RANGE_Y 294
#define RIO_RANGE_WIDTH 520

class GraphicsScene : public QGraphicsScene
{
    Q_OBJECT

public:
    GraphicsScene(QGraphicsView *parent);
    void creatRect(const int x,const int y,const int w,const int h);
    void SetBackGroundImage(QPixmap pix, int width, int height);

    GraphicsRectItem *m_RectItem = nullptr;

private:
    void setCursor(const QCursor & cursor );
    void mousePressEvent(QGraphicsSceneMouseEvent *event);
    void mouseMoveEvent(QGraphicsSceneMouseEvent *event);
    void mouseReleaseEvent(QGraphicsSceneMouseEvent *event);

    QRectF *range_rect;
};

#endif // GRAPHICSSCENE_H
