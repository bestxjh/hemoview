#include "image_view.h"

#include <QBrush>
#include <QGraphicsEllipseItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsScene>
#include <QPen>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>

namespace hemoview
{

ImageView::ImageView(QWidget* parent) : QGraphicsView(parent) {
    m_scene = new QGraphicsScene(this);
    setScene(m_scene);
    setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
    setDragMode(QGraphicsView::ScrollHandDrag);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setResizeAnchor(QGraphicsView::AnchorViewCenter);
    setBackgroundBrush(QColor(32, 34, 38));
}

void ImageView::setImage(const QImage& image) {
    // 覆盖物是 m_item 的子项，跟着 m_item 一起被 scene->clear() 删掉
    m_overlays.clear();
    m_scene->clear();
    m_item = nullptr;

    if (image.isNull()) {
        return;
    }

    m_item = m_scene->addPixmap(QPixmap::fromImage(image));
    m_scene->setSceneRect(m_item->boundingRect());
    fitToWindow();
}

void ImageView::clearImage() {
    m_overlays.clear();
    m_scene->clear();
    m_item = nullptr;
}

void ImageView::fitToWindow() {
    if (m_item == nullptr) {
        return;
    }
    fitInView(m_item, Qt::KeepAspectRatio);
    m_zoom = transform().m11();
    m_fitOnResize = true;
    emit zoomChanged(m_zoom);
}

void ImageView::setOverlays(const std::vector<Overlay>& overlays) {
    clearOverlays();
    if (m_item == nullptr) {
        return;
    }

    // 线宽用 cosmetic pen：缩放时框线保持 1px，不会跟着放大成粗条
    QPen pen(QColor(0, 220, 120));
    pen.setCosmetic(true);
    pen.setWidth(1);

    const QRectF imageRect = m_item->boundingRect();
    const double markRadius = std::max(2.0, imageRect.width() / 250.0);
    const QBrush markBrush(QColor(0, 220, 120));

    m_overlays.reserve(overlays.size() * 2);
    for (const auto& overlay : overlays) {
        auto* box = new QGraphicsRectItem(overlay.box, m_item);
        box->setPen(pen);
        box->setBrush(Qt::NoBrush);
        m_overlays.push_back(box);

        if (!overlay.centroid.isNull()) {
            auto* dot = new QGraphicsEllipseItem(
                QRectF(overlay.centroid.x() - markRadius, overlay.centroid.y() - markRadius,
                       markRadius * 2.0, markRadius * 2.0),
                m_item);
            dot->setPen(Qt::NoPen);
            dot->setBrush(markBrush);
            m_overlays.push_back(dot);
        }
    }
}

void ImageView::clearOverlays() {
    for (QGraphicsItem* item : m_overlays) {
        delete item;  // 子项，删掉即从 m_item / scene 摘除
    }
    m_overlays.clear();
}

void ImageView::wheelEvent(QWheelEvent* event) {
    if (m_item == nullptr) {
        event->ignore();
        return;
    }

    const double factor = event->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    applyZoom(factor);
    event->accept();
}

void ImageView::resizeEvent(QResizeEvent* event) {
    QGraphicsView::resizeEvent(event);
    if (m_fitOnResize) {
        fitToWindow();
    }
}

void ImageView::applyZoom(double factor) {
    const double next = m_zoom * factor;
    if (next < 0.05 || next > 40.0) {
        return;
    }

    scale(factor, factor);
    m_zoom = next;
    m_fitOnResize = false;
    emit zoomChanged(m_zoom);
}

} // namespace hemoview
