#ifndef GRAPHICSRECTITEM_H
#define GRAPHICSRECTITEM_H

#include <QGraphicsItem>
#include <QGraphicsScene>
#include "sizehandlerect.h"

#define MIN_SIZE 520
#define PEN_SIZE 10

//#define CHANGE_SIZE                             //可调边框大小

class GraphicsRectItem : public QGraphicsItem
{
public:
    GraphicsRectItem(const QRect & rect,const QRectF *range_rect,QGraphicsItem *parent = nullptr);

    QRectF boundingRect() const;
    virtual void resizeTo(SizeHandleRect::Direction dir, const QPointF & point );
    void move(const QPointF & point);
    virtual Qt::CursorShape getCursor(SizeHandleRect::Direction dir );
    SizeHandleRect::Direction  hitTest( const QPointF & point ) const;
    virtual QRectF  rect() const;
    virtual void updateGeometry();
    void SetRectPosition(const int x,const int y,const int w,const int h);
    QRectF m_rect;

private:
    typedef QVector<SizeHandleRect*> Handles;
    Handles m_handles;
    int selection_handle_size = PEN_SIZE;
    QGraphicsScene *parent_;
    const QRectF *range_rect_ = nullptr;

protected:
    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget);

    void setState(SelectionHandleState st);
    QVariant itemChange(GraphicsItemChange change, const QVariant &value);
};

#endif // GRAPHICSRECTITEM_H
