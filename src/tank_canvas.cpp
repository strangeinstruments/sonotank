#include "tank_canvas.h"
#include "controller.h"

#include <QHoverEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>

namespace sonotank {

namespace {
inline uint8_t clampByte(float v) {
    return static_cast<uint8_t>(std::max(0.0f, std::min(255.0f, v)));
}

inline QRgb lerpRgb(int r0, int g0, int b0, int r1, int g1, int b1, float t) {
    t = std::max(0.0f, std::min(1.0f, t));
    return qRgb(
        clampByte(r0 + (r1 - r0) * t),
        clampByte(g0 + (g1 - g0) * t),
        clampByte(b0 + (b1 - b0) * t)
    );
}

inline QRgb blendRgb(QRgb a, int r1, int g1, int b1, float t) {
    return lerpRgb(qRed(a), qGreen(a), qBlue(a), r1, g1, b1, t);
}

void drawBadge(QPainter* painter, const QPointF& pos, const QString& text, const QColor& fg, bool darkMode) {
    QFontMetrics fm(painter->font());
    const int tw = fm.horizontalAdvance(text);
    const int th = fm.height();
    const QRectF box(pos.x() - 3.0, pos.y() - th + 2.0, tw + 6.0, th + 1.0);
    painter->setPen(QPen(darkMode ? QColor(36, 46, 56, 220) : QColor(180, 174, 162, 220), 1.0));
    painter->setBrush(darkMode ? QColor(10, 14, 18, 220) : QColor(246, 244, 238, 230));
    painter->drawRoundedRect(box, 2.5, 2.5);
    painter->setPen(fg);
    painter->drawText(QPointF(pos.x(), pos.y()), text);
}
} // namespace

TankCanvas::TankCanvas(QQuickItem* parent)
    : QQuickPaintedItem(parent)
    , m_image(WaveEngine::kWidth, WaveEngine::kHeight, QImage::Format_RGB32)
{
    setAcceptedMouseButtons(Qt::LeftButton | Qt::RightButton);
    setAcceptHoverEvents(true);
    setRenderTarget(QQuickPaintedItem::Image);
    m_image.fill(QColor(13, 17, 20));
    rebuildLuts();
}

QObject* TankCanvas::controller() const { return m_controller; }

void TankCanvas::setController(QObject* ctrl) {
    auto* c = qobject_cast<Controller*>(ctrl);
    if (m_controller == c) return;
    m_controller = c;
    if (m_controller) {
        m_controller->registerTankCanvas(this);
    }
    emit controllerChanged();
}

void TankCanvas::setVizMode(int mode) {
    if (m_vizMode == mode) return;
    m_vizMode = mode;
    m_lutsDirty = true;
    emit vizModeChanged();
    rebuildImage();
    update();
}

void TankCanvas::setDarkMode(bool dark) {
    if (m_darkMode == dark) return;
    m_darkMode = dark;
    m_lutsDirty = true;
    emit darkModeChanged();
    rebuildImage();
    update();
}

void TankCanvas::setActiveTool(int tool) {
    if (m_activeTool == tool) return;
    m_activeTool = tool;
    emit activeToolChanged();
    update();
}

void TankCanvas::setBrushRadius(qreal r) {
    if (qFuzzyCompare(m_brushRadius, r)) return;
    m_brushRadius = r;
    emit brushRadiusChanged();
    update();
}

void TankCanvas::updateSnapshot(const VisualSnapshot& snap) {
    m_snap = snap;
    rebuildImage();
    update();
}

QRectF TankCanvas::tankRect() const {
    const qreal padX = 18.0;
    const qreal padTop = 46.0;
    const qreal padBot = 44.0;
    const qreal availW = std::max<qreal>(10.0, width() - 2.0 * padX);
    const qreal availH = std::max<qreal>(10.0, height() - padTop - padBot);
    const qreal aspect = static_cast<qreal>(WaveEngine::kWidth) / static_cast<qreal>(WaveEngine::kHeight);
    qreal w = availW;
    qreal h = w / aspect;
    if (h > availH) {
        h = availH;
        w = h * aspect;
    }
    return QRectF((width() - w) * 0.5, padTop + (availH - h) * 0.5, w, h);
}

QPointF TankCanvas::screenToGrid(const QPointF& pt) const {
    const QRectF r = tankRect();
    const qreal gx = ((pt.x() - r.left()) / r.width()) * WaveEngine::kWidth;
    const qreal gy = ((pt.y() - r.top()) / r.height()) * WaveEngine::kHeight;
    return QPointF(
        std::max<qreal>(0.0, std::min<qreal>(WaveEngine::kWidth - 1, gx)),
        std::max<qreal>(0.0, std::min<qreal>(WaveEngine::kHeight - 1, gy))
    );
}

QPointF TankCanvas::gridToScreen(float gx, float gy) const {
    const QRectF r = tankRect();
    return QPointF(
        r.left() + (static_cast<qreal>(gx) / WaveEngine::kWidth) * r.width(),
        r.top() + (static_cast<qreal>(gy) / WaveEngine::kHeight) * r.height()
    );
}

void TankCanvas::rebuildLuts() {
    // Precompute Schlieren wave & energy lookup tables (eliminates per-pixel pow/tanh/sqrt!)
    for (int i = 0; i <= 512; ++i) {
        const float p = (static_cast<float>(i) - 256.0f) / 128.0f; // [-2.0, +2.0]
        const float pAbs = std::tanh(std::abs(p) * 5.2f);
        const float pLift = std::pow(pAbs, 0.68f);
        if (m_darkMode) {
            m_waveLut[i] = (p >= 0.0f)
                ? lerpRgb(12, 17, 22, 156, 232, 248, pLift)
                : lerpRgb(12, 17, 22, 16, 48, 86, pLift);
        } else {
            m_waveLut[i] = (p >= 0.0f)
                ? lerpRgb(242, 239, 232, 14, 96, 118, pLift)
                : lerpRgb(242, 239, 232, 186, 94, 62, pLift);
        }
    }

    for (int i = 0; i < 256; ++i) {
        const float norm = static_cast<float>(i) / 255.0f;
        const float iScaled = std::min(1.0f, std::pow(norm, 0.72f));
        if (m_darkMode) {
            if (iScaled < 0.55f) {
                m_energyLut[i] = lerpRgb(10, 13, 17, 178, 108, 34, iScaled / 0.55f);
            } else {
                m_energyLut[i] = lerpRgb(178, 108, 34, 255, 228, 140, (iScaled - 0.55f) / 0.45f);
            }
        } else {
            m_energyLut[i] = lerpRgb(242, 239, 232, 184, 98, 24, iScaled);
        }
    }
    m_lutsDirty = false;
}

void TankCanvas::rebuildImage() {
    if (m_snap.width != WaveEngine::kWidth || m_snap.height != WaveEngine::kHeight) return;
    if (m_lutsDirty) rebuildLuts();

    const int W = WaveEngine::kWidth;
    const int H = WaveEngine::kHeight;
    const uint8_t* matArr = m_snap.material.data();
    const float* pArr = m_snap.pressure.data();
    const float* iArr = m_snap.intensity.data();

    for (int y = 0; y < H; ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(m_image.scanLine(y));
        const int row = y * W;
        for (int x = 0; x < W; ++x) {
            const int idx = row + x;
            const auto mat = static_cast<CellMaterial>(matArr[idx]);

            if (mat == CellMaterial::Wall) {
                const bool hatch = ((x + y) & 3) == 0;
                line[x] = m_darkMode
                    ? (hatch ? qRgb(166, 152, 124) : qRgb(188, 173, 142))
                    : (hatch ? qRgb(62, 68, 74) : qRgb(46, 52, 58));
                continue;
            }

            QRgb col;
            if (m_vizMode == 0) {
                int pi = static_cast<int>(pArr[idx] * 128.0f + 256.5f);
                pi = std::max(0, std::min(512, pi));
                col = m_waveLut[pi];
            } else if (m_vizMode == 1) {
                int ii = static_cast<int>(std::min(1.0f, std::sqrt(iArr[idx]) * 6.5f) * 255.0f);
                col = m_energyLut[std::max(0, std::min(255, ii))];
            } else {
                int pi = static_cast<int>(pArr[idx] * 128.0f + 256.5f);
                pi = std::max(0, std::min(512, pi));
                const float e = std::min(1.0f, std::sqrt(iArr[idx]) * 5.2f);
                col = m_darkMode
                    ? blendRgb(m_waveLut[pi], 240, 180, 74, e * 0.52f)
                    : blendRgb(m_waveLut[pi], 196, 128, 30, e * 0.42f);
            }

            if (mat == CellMaterial::Lens) {
                // Crisp optical glass boundary rim + translucent teal interior
                const bool isEdge = (x > 0 && matArr[idx - 1] != 2)
                                 || (x + 1 < W && matArr[idx + 1] != 2)
                                 || (y > 0 && matArr[idx - W] != 2)
                                 || (y + 1 < H && matArr[idx + W] != 2);
                if (isEdge) {
                    col = m_darkMode ? qRgb(92, 224, 228) : qRgb(12, 126, 138);
                } else {
                    col = m_darkMode
                        ? blendRgb(col, 34, 136, 144, 0.30f)
                        : blendRgb(col, 24, 132, 140, 0.24f);
                }
            } else if (mat == CellMaterial::Foam) {
                const bool dot = ((x & 1) ^ (y & 1)) != 0;
                col = m_darkMode
                    ? blendRgb(col, dot ? 56 : 34, dot ? 46 : 32, dot ? 50 : 36, 0.76f)
                    : blendRgb(col, dot ? 170 : 194, dot ? 164 : 188, dot ? 158 : 182, 0.68f);
            }

            line[x] = col;
        }
    }
}

void TankCanvas::paint(QPainter* painter) {
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QColor outerBg = m_darkMode ? QColor(11, 14, 17) : QColor(235, 231, 222);
    painter->fillRect(boundingRect(), outerBg);

    const QRectF r = tankRect();
    painter->drawImage(r, m_image);

    // Optical tank bezel & calibrated ticks
    const QColor bezelCol = m_darkMode ? QColor(46, 56, 66) : QColor(162, 156, 144);
    painter->setPen(QPen(bezelCol, 1.0));
    painter->drawRect(r);

    const QColor tickCol = m_darkMode ? QColor(82, 96, 110, 170) : QColor(116, 112, 104, 170);
    painter->setPen(QPen(tickCol, 1.0));
    for (int i = 1; i < 16; ++i) {
        const qreal tx = r.left() + (r.width() * i) / 16.0;
        const qreal len = (i % 4 == 0) ? 6.0 : 3.0;
        painter->drawLine(QPointF(tx, r.top() - len), QPointF(tx, r.top()));
        painter->drawLine(QPointF(tx, r.bottom()), QPointF(tx, r.bottom() + len));
    }
    for (int i = 1; i < 10; ++i) {
        const qreal ty = r.top() + (r.height() * i) / 10.0;
        const qreal len = (i % 5 == 0) ? 6.0 : 3.0;
        painter->drawLine(QPointF(r.left() - len, ty), QPointF(r.left(), ty));
        painter->drawLine(QPointF(r.right(), ty), QPointF(r.right() + len, ty));
    }

    QFont tagFont("Monospace", 8);
    tagFont.setBold(true);
    painter->setFont(tagFont);

    // Draw Emitter transducer with high-contrast dark halo + badge
    const QPointF emPt = gridToScreen(m_snap.emitterX, m_snap.emitterY);
    const QColor emCol = m_darkMode ? QColor(246, 180, 66) : QColor(206, 102, 18);
    const QColor haloBg = m_darkMode ? QColor(10, 14, 18, 210) : QColor(248, 246, 240, 220);

    painter->setPen(QPen(haloBg, 4.0));
    painter->setBrush(haloBg);
    painter->drawEllipse(emPt, 12.5, 12.5);
    painter->setPen(QPen(emCol, 2.0));
    painter->setBrush(QColor(emCol.red(), emCol.green(), emCol.blue(), 48));
    painter->drawEllipse(emPt, 11.5, 11.5);
    painter->setPen(Qt::NoPen);
    painter->setBrush(emCol);
    painter->drawEllipse(emPt, 4.5, 4.5);

    drawBadge(painter, QPointF(emPt.x() - 14, emPt.y() - 17), "EMIT", emCol, m_darkMode);

    // Draw Binaural Hydrophone (Left ear UP -Y when facing right +X, Right ear DOWN +Y)
    const QPointF hyPt = gridToScreen(m_snap.hydroX, m_snap.hydroY);
    const float dx = std::sin(m_snap.hydroAngle) * (WaveEngine::kEarSpacing * 0.5f);
    const float dy = -std::cos(m_snap.hydroAngle) * (WaveEngine::kEarSpacing * 0.5f);
    const QPointF earL = gridToScreen(m_snap.hydroX + dx, m_snap.hydroY + dy);
    const QPointF earR = gridToScreen(m_snap.hydroX - dx, m_snap.hydroY - dy);

    const QColor colL = m_darkMode ? QColor(116, 224, 248) : QColor(12, 118, 148);
    const QColor colR = m_darkMode ? QColor(246, 200, 104) : QColor(196, 112, 22);
    const QColor bridgeCol = m_darkMode ? QColor(224, 234, 242) : QColor(36, 44, 52);

    // Subtle acoustic reception halo scaled by live RMS
    const qreal rmsAvg = 0.5 * (m_snap.rmsL + m_snap.rmsR);
    const qreal haloR = 17.0 + std::min<qreal>(18.0, rmsAvg * 34.0);
    painter->setPen(QPen(QColor(colL.red(), colL.green(), colL.blue(), 110), 1.1, Qt::DashLine));
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(hyPt, haloR, haloR);

    // Caliper bar & forward orientation pointer (with dark outline for contrast)
    painter->setPen(QPen(haloBg, 4.2, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(earL, earR);
    const QPointF fwd(hyPt.x() + std::cos(m_snap.hydroAngle) * 14.0,
                      hyPt.y() + std::sin(m_snap.hydroAngle) * 14.0);
    painter->drawLine(hyPt, fwd);

    painter->setPen(QPen(bridgeCol, 2.0, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(earL, earR);
    painter->setPen(QPen(bridgeCol, 1.5, Qt::SolidLine, Qt::RoundCap));
    painter->drawLine(hyPt, fwd);

    // Left and Right capsules with crisp outline
    painter->setPen(QPen(haloBg, 2.0));
    painter->setBrush(colL);
    painter->drawEllipse(earL, 5.5, 5.5);
    painter->setBrush(colR);
    painter->drawEllipse(earR, 5.5, 5.5);

    drawBadge(painter, QPointF(earL.x() + 9, earL.y() + 4), "L", colL, m_darkMode);
    drawBadge(painter, QPointF(earR.x() + 9, earR.y() + 4), "R", colR, m_darkMode);

    // Hover brush preview when in a drawing tool
    if (m_hovering && m_activeTool >= 1 && r.contains(m_hoverPos)) {
        const qreal cellPx = r.width() / static_cast<qreal>(WaveEngine::kWidth);
        const qreal radPx = std::max<qreal>(4.0, m_brushRadius * cellPx);
        QColor bCol = m_darkMode ? QColor(220, 228, 236, 180) : QColor(40, 48, 56, 180);
        if (m_activeTool == 1) bCol = QColor(200, 184, 150, 210);
        else if (m_activeTool == 2) bCol = QColor(64, 194, 198, 210);
        else if (m_activeTool == 3) bCol = QColor(156, 134, 146, 210);
        painter->setPen(QPen(bCol, 1.4, Qt::DashLine));
        painter->setBrush(Qt::NoBrush);
        painter->drawEllipse(m_hoverPos, radPx, radPx);
    }
}

void TankCanvas::mousePressEvent(QMouseEvent* event) {
    if (!m_controller) return;
    forceActiveFocus();

    const QPointF pos = event->position();
    const QRectF r = tankRect();
    if (!r.contains(pos)) return;

    const QPointF g = screenToGrid(pos);

    if (event->button() == Qt::RightButton) {
        m_controller->dropImpulse(static_cast<float>(g.x()), static_cast<float>(g.y()));
        return;
    }

    if (m_activeTool == 0) {
        const QPointF emPt = gridToScreen(m_snap.emitterX, m_snap.emitterY);
        const QPointF hyPt = gridToScreen(m_snap.hydroX, m_snap.hydroY);
        const qreal dEm = std::hypot(pos.x() - emPt.x(), pos.y() - emPt.y());
        const qreal dHy = std::hypot(pos.x() - hyPt.x(), pos.y() - hyPt.y());

        if (dHy <= 26.0 && dHy <= dEm) {
            m_dragTarget = DragTarget::Hydrophone;
        } else if (dEm <= 26.0) {
            m_dragTarget = DragTarget::Emitter;
            if (m_controller->orbitEnabled()) {
                m_controller->setOrbitEnabled(false);
            }
        } else {
            m_dragTarget = DragTarget::None;
            m_controller->dropImpulse(static_cast<float>(g.x()), static_cast<float>(g.y()));
        }
    } else {
        m_dragTarget = DragTarget::Paint;
        m_controller->beginPaintStroke();
        m_lastPaintGrid = g;
        m_controller->paintAt(static_cast<float>(g.x()), static_cast<float>(g.y()),
                              static_cast<float>(m_brushRadius), m_activeTool);
    }
}

void TankCanvas::mouseMoveEvent(QMouseEvent* event) {
    if (!m_controller || m_dragTarget == DragTarget::None) return;
    const QPointF pos = event->position();
    m_hoverPos = pos;
    const QPointF g = screenToGrid(pos);

    if (m_dragTarget == DragTarget::Emitter) {
        m_controller->setEmitterPos(static_cast<float>(g.x()), static_cast<float>(g.y()));
    } else if (m_dragTarget == DragTarget::Hydrophone) {
        m_controller->setHydrophonePos(static_cast<float>(g.x()), static_cast<float>(g.y()));
    } else if (m_dragTarget == DragTarget::Paint) {
        m_controller->paintLine(
            static_cast<float>(m_lastPaintGrid.x()), static_cast<float>(m_lastPaintGrid.y()),
            static_cast<float>(g.x()), static_cast<float>(g.y()),
            static_cast<float>(m_brushRadius), m_activeTool
        );
        m_lastPaintGrid = g;
    }
}

void TankCanvas::mouseReleaseEvent(QMouseEvent* event) {
    Q_UNUSED(event);
    m_dragTarget = DragTarget::None;
}

void TankCanvas::hoverMoveEvent(QHoverEvent* event) {
    m_hovering = true;
    m_hoverPos = event->position();
    if (m_activeTool >= 1) update();
}

void TankCanvas::hoverLeaveEvent(QHoverEvent* event) {
    Q_UNUSED(event);
    m_hovering = false;
    if (m_activeTool >= 1) update();
}

void TankCanvas::wheelEvent(QWheelEvent* event) {
    if (!m_controller) return;
    const qreal delta = event->angleDelta().y() > 0 ? 15.0 : -15.0;
    if (m_activeTool >= 1 && (event->modifiers() & Qt::ControlModifier)) {
        setBrushRadius(std::max<qreal>(1.0, std::min<qreal>(8.0, m_brushRadius + (delta > 0 ? 0.5 : -0.5))));
    } else {
        m_controller->rotateHydrophoneDeg(delta);
    }
    event->accept();
}

} // namespace sonotank
