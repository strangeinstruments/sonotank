#pragma once

#include "wave_engine.h"

#include <QImage>
#include <QQuickPaintedItem>

namespace sonotank {

class Controller;

class TankCanvas : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QObject* controller READ controller WRITE setController NOTIFY controllerChanged)
    Q_PROPERTY(int vizMode READ vizMode WRITE setVizMode NOTIFY vizModeChanged)
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    Q_PROPERTY(int activeTool READ activeTool WRITE setActiveTool NOTIFY activeToolChanged)
    Q_PROPERTY(qreal brushRadius READ brushRadius WRITE setBrushRadius NOTIFY brushRadiusChanged)

public:
    explicit TankCanvas(QQuickItem* parent = nullptr);

    QObject* controller() const;
    void setController(QObject* ctrl);

    int vizMode() const { return m_vizMode; }
    void setVizMode(int mode);

    bool darkMode() const { return m_darkMode; }
    void setDarkMode(bool dark);

    int activeTool() const { return m_activeTool; }
    void setActiveTool(int tool);

    qreal brushRadius() const { return m_brushRadius; }
    void setBrushRadius(qreal r);

    void updateSnapshot(const VisualSnapshot& snap);
    void paint(QPainter* painter) override;

signals:
    void controllerChanged();
    void vizModeChanged();
    void darkModeChanged();
    void activeToolChanged();
    void brushRadiusChanged();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void hoverMoveEvent(QHoverEvent* event) override;
    void hoverLeaveEvent(QHoverEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    enum class DragTarget { None, Emitter, Hydrophone, Paint };

    QRectF tankRect() const;
    QPointF screenToGrid(const QPointF& pt) const;
    QPointF gridToScreen(float gx, float gy) const;
    void rebuildLuts();
    void rebuildImage();

    Controller* m_controller = nullptr;
    VisualSnapshot m_snap;
    QImage m_image;
    std::array<QRgb, 513> m_waveLut{};
    std::array<QRgb, 256> m_energyLut{};
    bool m_lutsDirty = true;

    int m_vizMode = 0; // 0 = Schlieren Wave, 1 = Standing-Wave Intensity, 2 = Combined Caustic
    bool m_darkMode = true;
    int m_activeTool = 0; // 0 = Probe/Pluck, 1 = Wall, 2 = Lens, 3 = Foam, 4 = Erase
    qreal m_brushRadius = 2.6;

    DragTarget m_dragTarget = DragTarget::None;
    QPointF m_lastPaintGrid;
    QPointF m_hoverPos{-1, -1};
    bool m_hovering = false;
};

} // namespace sonotank
