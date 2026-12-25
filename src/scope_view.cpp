#include "scope_view.h"
#include "controller.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

#include <algorithm>

namespace sonotank {

ScopeView::ScopeView(QQuickItem* parent)
    : QQuickPaintedItem(parent)
{
    setAcceptedMouseButtons(Qt::LeftButton);
}

QObject* ScopeView::controller() const { return m_controller; }

void ScopeView::setController(QObject* ctrl) {
    auto* c = qobject_cast<Controller*>(ctrl);
    if (m_controller == c) return;
    m_controller = c;
    if (m_controller) {
        m_controller->registerScopeView(this);
    }
    emit controllerChanged();
}

void ScopeView::setDarkMode(bool dark) {
    if (m_darkMode == dark) return;
    m_darkMode = dark;
    emit darkModeChanged();
    update();
}

void ScopeView::setLissajous(bool xy) {
    if (m_lissajous == xy) return;
    m_lissajous = xy;
    emit lissajousChanged();
    update();
}

void ScopeView::updateScope(const std::array<float, 256>& left, const std::array<float, 256>& right) {
    m_left = left;
    m_right = right;
    update();
}

void ScopeView::mousePressEvent(QMouseEvent* event) {
    Q_UNUSED(event);
    setLissajous(!m_lissajous);
}

void ScopeView::paint(QPainter* painter) {
    painter->setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = boundingRect().adjusted(1, 1, -1, -1);
    const QColor bg = m_darkMode ? QColor(10, 14, 17) : QColor(246, 244, 238);
    const QColor grid = m_darkMode ? QColor(34, 44, 52) : QColor(206, 200, 188);
    const QColor colL = m_darkMode ? QColor(116, 224, 248) : QColor(12, 118, 148);
    const QColor colR = m_darkMode ? QColor(246, 200, 104) : QColor(196, 112, 22);
    const QColor labelCol = m_darkMode ? QColor(122, 138, 152) : QColor(106, 102, 96);

    painter->fillRect(r, bg);
    painter->setPen(QPen(grid, 1.0));
    painter->drawRect(r);

    if (m_lissajous) {
        // XY Binaural Phase Lissajous figure
        painter->setPen(QPen(grid, 0.8, Qt::DotLine));
        painter->drawLine(QPointF(r.left(), r.center().y()), QPointF(r.right(), r.center().y()));
        painter->drawLine(QPointF(r.center().x(), r.top()), QPointF(r.center().x(), r.bottom()));

        const qreal cx = r.center().x();
        const qreal cy = r.center().y();
        const qreal scale = std::min(r.width(), r.height()) * 0.42;
        QPainterPath path;
        for (int i = 0; i < 256; ++i) {
            const qreal x = cx + std::max(-1.0f, std::min(1.0f, m_left[i] * 1.6f)) * scale;
            const qreal y = cy - std::max(-1.0f, std::min(1.0f, m_right[i] * 1.6f)) * scale;
            if (i == 0) path.moveTo(x, y);
            else path.lineTo(x, y);
        }
        painter->setPen(QPen(colL, 1.5));
        painter->drawPath(path);
    } else {
        // Dual-lane L (top) and R (bottom) time-domain waveforms so both ears stay legible even at 0°
        const qreal midL = r.top() + r.height() * 0.36;
        const qreal midR = r.top() + r.height() * 0.72;
        const qreal amp = r.height() * 0.21;

        painter->setPen(QPen(grid, 0.8, Qt::DotLine));
        painter->drawLine(QPointF(r.left(), midL), QPointF(r.right(), midL));
        painter->drawLine(QPointF(r.left(), midR), QPointF(r.right(), midR));

        QPainterPath pathL, pathR;
        for (int i = 0; i < 256; ++i) {
            const qreal x = r.left() + (r.width() * i) / 255.0;
            const qreal yL = midL - std::max(-1.0f, std::min(1.0f, m_left[i] * 1.5f)) * amp;
            const qreal yR = midR - std::max(-1.0f, std::min(1.0f, m_right[i] * 1.5f)) * amp;
            if (i == 0) {
                pathL.moveTo(x, yL);
                pathR.moveTo(x, yR);
            } else {
                pathL.lineTo(x, yL);
                pathR.lineTo(x, yR);
            }
        }
        painter->setPen(QPen(colL, 1.4));
        painter->drawPath(pathL);
        painter->setPen(QPen(colR, 1.4));
        painter->drawPath(pathR);
    }

    QFont f("Monospace", 7);
    painter->setFont(f);
    painter->setPen(labelCol);
    painter->drawText(r.adjusted(6, 3, -6, -3), Qt::AlignTop | Qt::AlignLeft,
                      m_lissajous ? "XY PHASE  ·  CLICK FOR WAVE" : "L/R WAVE  ·  CLICK FOR XY PHASE");
}

} // namespace sonotank
