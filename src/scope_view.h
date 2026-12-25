#pragma once

#include "wave_engine.h"

#include <QQuickPaintedItem>

namespace sonotank {

class Controller;

class ScopeView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(QObject* controller READ controller WRITE setController NOTIFY controllerChanged)
    Q_PROPERTY(bool darkMode READ darkMode WRITE setDarkMode NOTIFY darkModeChanged)
    Q_PROPERTY(bool lissajous READ lissajous WRITE setLissajous NOTIFY lissajousChanged)

public:
    explicit ScopeView(QQuickItem* parent = nullptr);

    QObject* controller() const;
    void setController(QObject* ctrl);

    bool darkMode() const { return m_darkMode; }
    void setDarkMode(bool dark);

    bool lissajous() const { return m_lissajous; }
    void setLissajous(bool xy);

    void updateScope(const std::array<float, 256>& left, const std::array<float, 256>& right);
    void paint(QPainter* painter) override;

signals:
    void controllerChanged();
    void darkModeChanged();
    void lissajousChanged();

protected:
    void mousePressEvent(QMouseEvent* event) override;

private:
    Controller* m_controller = nullptr;
    std::array<float, 256> m_left{};
    std::array<float, 256> m_right{};
    bool m_darkMode = true;
    bool m_lissajous = false;
};

} // namespace sonotank
