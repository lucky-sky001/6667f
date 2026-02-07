#include "graphicsrectitem.h"
#include <QPen>
#include <QPainter>
#include <QDebug>

GraphicsRectItem::GraphicsRectItem(const QRect &rect, const QRectF *range_rect, QGraphicsItem *parent)
    :QGraphicsItem(parent)
{
    this->range_rect_ = range_rect;
    m_rect = rect;
    m_handles.reserve(SizeHandleRect::None);
    for (int i = SizeHandleRect::LeftTop; i <= SizeHandleRect::Left; ++i) {
        SizeHandleRect *shr = new SizeHandleRect(this, QRectF(0,0,PEN_SIZE,PEN_SIZE), static_cast<SizeHandleRect::Direction>(i));
        m_handles.push_back(shr);
    }
    updateGeometry();
    setFlag(QGraphicsItem::ItemIsMovable,true);
    setFlag(QGraphicsItem::ItemIsSelectable,true);
    setFlag(QGraphicsItem::ItemSendsGeometryChanges,true);
    this->setAcceptHoverEvents(true);
}

void GraphicsRectItem::resizeTo(SizeHandleRect::Direction dir, const QPointF &point)
{
    QPointF local = mapFromScene(point);
    QString dirName;

    QRect delta =m_rect.toRect();
    switch (dir) {
    case SizeHandleRect::LeftTop:
        delta.setTopLeft(local.toPoint());

        break;
    case SizeHandleRect::Top:
        dirName = "Top";
        delta.setTop(local.y());
        break;

    case SizeHandleRect::RightTop:
        dirName = "RightTop";
        delta.setTopRight(local.toPoint());
        break;

    case SizeHandleRect::Left:
        dirName = "Left";
        delta.setLeft(local.x());
        break;
    case SizeHandleRect::Right:
        dirName = "Rigth";
        delta.setRight(local.x());
        break;

    case SizeHandleRect::LeftBottom:
        dirName = "LeftBottom";
        delta.setBottomLeft(local.toPoint());
        break;

    case SizeHandleRect::Bottom:
        dirName = "Bottom";
        delta.setBottom(local.y());
        break;

    case SizeHandleRect::RightBottom:
        dirName = "RightBottom";
        delta.setBottomRight(local.toPoint());
        break;

    default:
        break;
    }
    prepareGeometryChange();
//    if(m_isSquare)
//    {
//        delta.setHeight(delta.width());
//    }
    m_rect =delta;
    updateGeometry();
}

void GraphicsRectItem::move(const QPointF &point)
{
    QPointF focus_local = mapFromScene(point);
    QRectF delta = QRectF(focus_local, m_rect.size());

    prepareGeometryChange();
    m_rect =delta;
    updateGeometry();
}

void GraphicsRectItem::SetRectPosition(const int x,const int y,const int w,const int h)
{
    QRectF delta = QRectF(x,y,w,h);
    prepareGeometryChange();
    m_rect =delta;
    updateGeometry();
}

Qt::CursorShape GraphicsRectItem::getCursor(SizeHandleRect::Direction dir)
{
    switch (dir) {
    case SizeHandleRect::Right:
        return Qt::SizeHorCursor;
    case SizeHandleRect::RightTop:
        return Qt::SizeBDiagCursor;
    case SizeHandleRect::RightBottom:
        return Qt::SizeFDiagCursor;
    case SizeHandleRect::LeftBottom:
        return Qt::SizeBDiagCursor;
    case SizeHandleRect::Bottom:
        return Qt::SizeVerCursor;
    case SizeHandleRect::LeftTop:
        return Qt::SizeFDiagCursor;
    case SizeHandleRect::Left:
        return Qt::SizeHorCursor;
    case SizeHandleRect::Top:
        return Qt::SizeVerCursor;
    default:
        break;
    }
    return Qt::ArrowCursor;
}

SizeHandleRect::Direction GraphicsRectItem::hitTest(const QPointF &point) const
{
    const Handles::const_iterator hend =  m_handles.end();
    for (Handles::const_iterator it = m_handles.begin(); it != hend; ++it)
    {
        if ((*it)->hitTest(point) ){
            return (*it)->dir();
        }
    }
    return SizeHandleRect::None;
}

void GraphicsRectItem::paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget)
{
    Q_UNUSED(option);
    Q_UNUSED(widget);

    QPen pen =painter->pen();
    pen.setWidth(PEN_SIZE);
    pen.setColor(QColor(255, 0, 0));
    painter->setPen(pen);
    painter->drawRect(rect());
}

void GraphicsRectItem::updateGeometry()
{
    const QRectF &rect = this->boundingRect();

    const Handles::iterator hend =  m_handles.end();
    for (Handles::iterator it = m_handles.begin(); it != hend; ++it) {
        SizeHandleRect *hndl = *it;
        switch (hndl->dir()) {
        case SizeHandleRect::LeftTop:
            hndl->move(rect.x() - selection_handle_size / 2, rect.y() - selection_handle_size / 2);
            break;
        case SizeHandleRect::Top:
            hndl->move(rect.x() + rect.width() / 2 - selection_handle_size / 2, rect.y() - selection_handle_size / 2);
            break;
        case SizeHandleRect::RightTop:
            hndl->move(rect.x() + rect.width() - selection_handle_size / 2, rect.y() - selection_handle_size / 2);
            break;
        case SizeHandleRect::Right:
            hndl->move(rect.x() + rect.width() - selection_handle_size / 2, rect.y() + rect.height() / 2 - selection_handle_size / 2);
            break;
        case SizeHandleRect::RightBottom:
            hndl->move(rect.x() + rect.width() - selection_handle_size / 2, rect.y() + rect.height() - selection_handle_size / 2);
            break;
        case SizeHandleRect::Bottom:
            hndl->move(rect.x() + rect.width() / 2 - selection_handle_size / 2, rect.y() + rect.height() - selection_handle_size / 2);
            break;
        case SizeHandleRect::LeftBottom:
            hndl->move(rect.x() - selection_handle_size / 2, rect.y() + rect.height() - selection_handle_size / 2);
            break;
        case SizeHandleRect::Left:
            hndl->move(rect.x() - selection_handle_size / 2, rect.y() + rect.height() / 2 - selection_handle_size / 2);
            break;
        case SizeHandleRect::Center:
            hndl->move(rect.center().x()  - selection_handle_size / 2 , rect.center().y() - selection_handle_size / 2);
            break;
        default:
            break;
        }
    }
}

QRectF GraphicsRectItem::rect() const
{
    qreal l,t,r,b;
    if(m_rect.left() < range_rect_->left())
    {
        l = range_rect_->left();
    }else if(m_rect.left() > range_rect_->right() - MIN_SIZE) {
        l = range_rect_->right() - MIN_SIZE;
    }else {
        l = m_rect.left();
    }

    if(m_rect.top() < range_rect_->top())
    {
        t = range_rect_->top();
    }else if(m_rect.top() > range_rect_->bottom() - MIN_SIZE) {
        t = range_rect_->bottom() - MIN_SIZE;
    }else {
        t = m_rect.top();
    }

    if(m_rect.right() > range_rect_->right())
    {
        r = range_rect_->right();
    }else if(m_rect.right() < range_rect_->left() + MIN_SIZE) {
        r = range_rect_->left() + MIN_SIZE;
    }else {
        r = m_rect.right();
    }

    if(m_rect.bottom() > range_rect_->bottom())
    {
        b = range_rect_->bottom();
    }else if(m_rect.bottom() < range_rect_->top() + MIN_SIZE) {
        b = range_rect_->top() + MIN_SIZE;
    }else {
        b = m_rect.bottom();
    }
    return QRectF(QPointF(l,t),QPointF(r,b));
}

void GraphicsRectItem::setState(SelectionHandleState st)
{
    const Handles::iterator hend =  m_handles.end();
    for (Handles::iterator it = m_handles.begin(); it != hend; ++it)
        (*it)->setState(st);
}

QVariant GraphicsRectItem::itemChange(QGraphicsItem::GraphicsItemChange change, const QVariant &value)
{
    if ( change == QGraphicsItem::ItemSelectedHasChanged ) {
        qDebug()<<" Item Selected : " << value.toString();
        #ifdef CHANGE_SIZE                                  
            setState(value.toBool() ? SelectionHandleActive : SelectionHandleOff);
        #endif
    }else if ( change == QGraphicsItem::ItemRotationHasChanged ){
        qDebug()<<"Item Rotation Changed:" << value.toString();
    }else if ( change == QGraphicsItem::ItemTransformOriginPointHasChanged ){
        qDebug()<<"ItemTransformOriginPointHasChanged:" << value.toPointF();
    }
    return QGraphicsItem::itemChange(change, value);
}

QRectF GraphicsRectItem::boundingRect() const
{
    return rect();
}
