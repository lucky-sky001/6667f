//
// Created by gfm on 2020/10/13.
//

#pragma once
#include <QGraphicsItem>


#include "../../include/face/face_result.h"
#include "../../../include/camera/renderer.h"

class FaceRectItem : public QGraphicsItem {
    QRectF boundingRect_;
    union {
        struct {
            int left;
            int top;
            int right;
            int bottom;
        };
        telpo::Rect rect_;
    };

public:
    explicit FaceRectItem(const QRect& rect, QGraphicsItem *parent = nullptr)
        : QGraphicsItem(parent)
        , boundingRect_(rect) {
    }

    QRectF boundingRect() const override {
        return boundingRect_;
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *option, QWidget *widget) override {
        if (rect_.isEmpty()) {
            return;
        }

        QPen pen(Qt::PenStyle::SolidLine);
        pen.setWidth(6);
        pen.setColor(Qt::blue);
        painter->setPen(pen);
        int rx = (right - left) / 5;//增加宽
        int ry = (bottom - top) / 5;//增加高
        painter->drawLine(left, top, left + rx, top);
        painter->drawLine(left, top, left, top + ry);
        painter->drawLine(left, bottom, left, bottom - ry);
        painter->drawLine(left, bottom, left + rx, bottom);
        painter->drawLine(right, top, right - rx, top);
        painter->drawLine(right, top, right, top + ry);
        painter->drawLine(right, bottom, right, bottom - ry);
        painter->drawLine(right, bottom, right - rx, bottom);
    }

    void setRect(const telpo::Rect& rect) {
        rect_ = rect;
    }

};

class FaceVideoRenderer : public telpo::DirectRenderer {
    std::shared_ptr<telpo::Rect> rect_;
    int dstWidth_;
    int dstHeight_;
public:
    FaceVideoRenderer(int dstWidth, int dstHeight) : DirectRenderer(dstWidth, dstHeight) {
        dstWidth_ = dstWidth - 6;
        dstHeight_ = dstHeight - 6;
    }

    void onDraw(HDC src, HDC dst) override {
        DirectRenderer::onDraw(src, dst);
        auto rect = std::atomic_load(&rect_);
        if (rect) {
            int rx = rect->width() / 5;//增加宽
            int ry = rect->height() / 5;//增加高
            unsigned color = 3;
            drawLine(dst, rect->left, rect->top, rect->left + rx, rect->top, color);
            drawLine(dst, rect->left, rect->top, rect->left, rect->top + ry, color);
            drawLine(dst, rect->left, rect->bottom, rect->left, rect->bottom - ry, color);
            drawLine(dst, rect->left, rect->bottom, rect->left + rx, rect->bottom, color);
            drawLine(dst, rect->right, rect->top, rect->right - rx, rect->top, color);
            drawLine(dst, rect->right, rect->top, rect->right, rect->top + ry, color);
            drawLine(dst, rect->right, rect->bottom, rect->right, rect->bottom - ry, color);
            drawLine(dst, rect->right, rect->bottom, rect->right - rx, rect->bottom, color);
        }
    }

    void setFaceRect(std::shared_ptr<telpo::Rect> rect) {
        if(rect) {
            if(rect->left < 6) rect->left  = 6;
            if(rect->top < 6) rect->top  = 6;
            if(rect->right > dstWidth_) rect->right  = dstWidth_;
            if(rect->bottom > dstHeight_) rect->bottom  = dstHeight_;
        }
        std::atomic_store(&rect_, std::move(rect));
    }


};