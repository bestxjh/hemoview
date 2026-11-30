#pragma once

#include <QGraphicsItem>
#include <QGraphicsView>
#include <QPointF>
#include <QRectF>

#include <vector>

class QGraphicsPixmapItem;
class QGraphicsScene;

namespace hemoview {

    /// 制作打开图片 + 缩放/平移的看图控件

    class ImageView : public QGraphicsView {
        Q_OBJECT

        public:
            /// 一层检测覆盖物，坐标是图像像素坐标
            struct Overlay {
                QRectF box;
                QPointF centroid;
            };

            explicit ImageView(QWidget* parent = nullptr);

            void setImage(const QImage& image);
            void clearImage();
            void fitToWindow();
            double zoom() const { return m_zoom; }

            /// 画检测框；传空表示清掉
            void setOverlays(const std::vector<Overlay>& overlays);
            void clearOverlays();
            bool hasOverlays() const { return !m_overlays.empty(); }

        signals:
            void zoomChanged(double zoom);

        protected:
            void wheelEvent(QWheelEvent* event) override;
            void resizeEvent(QResizeEvent* event) override;

        private:
            void applyZoom(double factor);

            QGraphicsScene* m_scene = nullptr;
            QGraphicsPixmapItem* m_item = nullptr;
            std::vector<QGraphicsItem*> m_overlays;  ///< 都是 m_item 的子项
            double m_zoom = 1.0;
            bool m_fitOnResize = true;
    };
}
