import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Sonotank 1.0

ApplicationWindow {
    id: win
    visible: true
    width: 1180
    height: 740
    minimumWidth: 760
    minimumHeight: 540
    title: "Sonotank — 2D Acoustic Wave Tank"

    // Palette tokens: Darkroom Schlieren (dark) vs Drafting Vellum (light)
    readonly property bool dark: ctrl.darkMode
    readonly property color bgWindow: dark ? "#0D1114" : "#F4F2EC"
    readonly property color bgRail: dark ? "#13181D" : "#EAE6DC"
    readonly property color bgControl: dark ? "#1B2229" : "#DFDAD0"
    readonly property color bgControlHover: dark ? "#242E38" : "#D4CFC4"
    readonly property color bgControlPress: dark ? "#151B20" : "#C8C2B5"
    readonly property color borderSubtle: dark ? "#26303A" : "#C7C1B4"
    readonly property color textPrimary: dark ? "#E8EEF2" : "#1C2126"
    readonly property color textSecondary: dark ? "#B2C0CC" : "#444D55"
    readonly property color textMuted: dark ? "#8D9DAA" : "#5A636B"
    readonly property color accentCyan: dark ? "#74E0F8" : "#0D708C"
    readonly property color accentAmber: dark ? "#F0AE3E" : "#C66816"
    readonly property color accentGreen: dark ? "#4CD97B" : "#1E8A44"
    readonly property color accentRed: dark ? "#E5645B" : "#C43830"
    readonly property color accentFg: dark ? "#0B1014" : "#FFFFFF"

    property bool showShortcuts: false
    property bool compactBar: width < 960

    color: bgWindow

    // Keyboard shortcuts (window-scoped)
    Shortcut { sequence: "Space"; onActivated: ctrl.paused = !ctrl.paused }
    Shortcut { sequence: "M"; onActivated: ctrl.muted = !ctrl.muted }
    Shortcut { sequence: "P"; onActivated: ctrl.pingEmitter() }
    Shortcut { sequence: "1"; onActivated: ctrl.activeTool = 0 }
    Shortcut { sequence: "2"; onActivated: ctrl.activeTool = 1 }
    Shortcut { sequence: "3"; onActivated: ctrl.activeTool = 2 }
    Shortcut { sequence: "4"; onActivated: ctrl.activeTool = 3 }
    Shortcut { sequence: "5"; onActivated: ctrl.activeTool = 4 }
    Shortcut { sequence: "V"; onActivated: ctrl.cycleVizMode() }
    Shortcut { sequence: "Q"; onActivated: ctrl.rotateHydrophoneDeg(-15) }
    Shortcut { sequence: "E"; onActivated: ctrl.rotateHydrophoneDeg(15) }
    Shortcut { sequence: "["; onActivated: ctrl.rotateHydrophoneDeg(-15) }
    Shortcut { sequence: "]"; onActivated: ctrl.rotateHydrophoneDeg(15) }
    Shortcut { sequence: "Left"; onActivated: ctrl.nudgeHydrophone(-2, 0) }
    Shortcut { sequence: "Right"; onActivated: ctrl.nudgeHydrophone(2, 0) }
    Shortcut { sequence: "Up"; onActivated: ctrl.nudgeHydrophone(0, -2) }
    Shortcut { sequence: "Down"; onActivated: ctrl.nudgeHydrophone(0, 2) }
    Shortcut { sequence: "Shift+Left"; onActivated: ctrl.nudgeEmitter(-2, 0) }
    Shortcut { sequence: "Shift+Right"; onActivated: ctrl.nudgeEmitter(2, 0) }
    Shortcut { sequence: "Shift+Up"; onActivated: ctrl.nudgeEmitter(0, -2) }
    Shortcut { sequence: "Shift+Down"; onActivated: ctrl.nudgeEmitter(0, 2) }
    Shortcut { sequences: [StandardKey.Undo]; onActivated: ctrl.undo() }
    Shortcut { sequences: [StandardKey.Redo]; onActivated: ctrl.redo() }
    Shortcut { sequences: [StandardKey.Save]; onActivated: ctrl.saveChamber() }
    Shortcut { sequences: [StandardKey.Open]; onActivated: ctrl.loadChamber() }
    Shortcut { sequence: "C"; onActivated: ctrl.clearGeometry() }
    Shortcut { sequence: "R"; onActivated: ctrl.resetPreset() }
    Shortcut { sequence: "T"; onActivated: ctrl.darkMode = !ctrl.darkMode }
    Shortcut { sequence: "X"; onActivated: ctrl.exportRirWav() }
    Shortcut { sequence: "?"; onActivated: win.showShortcuts = !win.showShortcuts }
    Shortcut {
        sequence: "Escape"
        onActivated: {
            if (win.showShortcuts) win.showShortcuts = false
            else if (ctrl.activeTool !== 0) ctrl.activeTool = 0
        }
    }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }

    // Reusable tactile instrument button with pressed state, high-contrast keycap & tooltip
    component InstButton: Rectangle {
        id: btn
        property string label: ""
        property string keyHint: ""
        property string tip: ""
        property bool active: false
        property bool danger: false
        property bool liveDot: false
        property color dotColor: win.accentGreen
        property bool enabledBtn: true
        signal clicked()

        implicitHeight: 26
        radius: 3
        opacity: enabledBtn ? 1.0 : 0.38
        color: {
            if (active) return danger ? win.accentRed : win.accentCyan
            if (ma.pressed && enabledBtn) return win.bgControlPress
            if (ma.containsMouse && enabledBtn) return win.bgControlHover
            return win.bgControl
        }
        border.width: 1
        border.color: active ? (danger ? win.accentRed : win.accentCyan) : win.borderSubtle

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 6
            anchors.rightMargin: 6
            spacing: 4

            Rectangle {
                visible: btn.liveDot
                width: 6; height: 6; radius: 3
                color: btn.active ? win.accentFg : btn.dotColor
            }

            Text {
                text: btn.label
                color: btn.active ? win.accentFg : win.textPrimary
                font.pixelSize: 11
                font.weight: btn.active ? Font.DemiBold : Font.Medium
                elide: Text.ElideRight
                Layout.fillWidth: true
                horizontalAlignment: (btn.keyHint === "" && !btn.liveDot) ? Text.AlignHCenter : Text.AlignLeft
            }

            Rectangle {
                visible: btn.keyHint !== ""
                implicitWidth: khText.implicitWidth + 6
                implicitHeight: 15
                radius: 2
                color: btn.active ? "#33000000" : win.bgWindow
                Text {
                    id: khText
                    anchors.centerIn: parent
                    text: btn.keyHint
                    color: btn.active ? win.accentFg : win.textSecondary
                    font.family: "Monospace"
                    font.pixelSize: 9
                    font.bold: true
                }
            }
        }

        MouseArea {
            id: ma
            anchors.fill: parent
            hoverEnabled: true
            enabled: btn.enabledBtn
            cursorShape: Qt.PointingHandCursor
            onClicked: btn.clicked()
        }

        ToolTip.visible: ma.containsMouse && btn.tip !== ""
        ToolTip.delay: 500
        ToolTip.text: btn.tip
    }

    // Reusable calibrated Braun/Tektronix vernier slider with hover, wheel & double-click reset
    component InstSlider: Item {
        id: sld
        property real from: 0
        property real to: 1
        property real value: 0.5
        property real defaultValue: 0.5
        property real stepSize: 0.01
        signal moved(real newValue)

        implicitHeight: 18
        readonly property real thumbW: 10
        readonly property real norm: Math.max(0, Math.min(1, (value - from) / Math.max(0.0001, to - from)))

        Rectangle {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.right: parent.right
            height: 4
            radius: 2
            color: win.bgControl
            border.width: 1
            border.color: sma.containsMouse ? win.accentCyan : win.borderSubtle

            Rectangle {
                width: parent.width * sld.norm
                height: parent.height
                radius: 2
                color: win.accentCyan
            }
        }

        Rectangle {
            x: sld.norm * Math.max(0, parent.width - sld.thumbW)
            anchors.verticalCenter: parent.verticalCenter
            width: sld.thumbW
            height: 14
            radius: 2
            color: (sma.pressed || sma.containsMouse) ? win.accentCyan : win.textPrimary
            border.width: 1
            border.color: win.bgWindow
        }

        MouseArea {
            id: sma
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            function updateFromX(mx) {
                var span = Math.max(1, width - sld.thumbW)
                var t = Math.max(0, Math.min(1, (mx - sld.thumbW * 0.5) / span))
                var raw = sld.from + t * (sld.to - sld.from)
                if (sld.stepSize > 0) raw = Math.round(raw / sld.stepSize) * sld.stepSize
                sld.moved(Math.max(sld.from, Math.min(sld.to, raw)))
            }
            onPressed: function(mouse) { updateFromX(mouse.x) }
            onPositionChanged: function(mouse) { if (pressed) updateFromX(mouse.x) }
            onDoubleClicked: sld.moved(sld.defaultValue)
            onWheel: function(wheel) {
                var dir = wheel.angleDelta.y > 0 ? 1 : -1
                var next = sld.value + dir * sld.stepSize * 2
                sld.moved(Math.max(sld.from, Math.min(sld.to, next)))
                wheel.accepted = true
            }
        }
    }

    // Calibrated section header with hairline rule
    component SectionHeader: RowLayout {
        property string title: ""
        Layout.fillWidth: true
        spacing: 6
        Text {
            text: parent.title
            color: win.textSecondary
            font.family: "Monospace"
            font.pixelSize: 10
            font.letterSpacing: 1.0
            font.weight: Font.Bold
        }
        Rectangle {
            Layout.fillWidth: true
            height: 1
            color: win.borderSubtle
        }
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Top Instrument Strip: Brand | Sculpting Tools | Undo/Redo/Clear | Transport | Audio | Help
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 40
            color: win.bgRail

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                spacing: 5

                RowLayout {
                    spacing: 6
                    Image {
                        source: "qrc:/sonotank.svg"
                        sourceSize.width: 18
                        sourceSize.height: 18
                    }
                    Text {
                        text: "SONOTANK"
                        color: win.textPrimary
                        font.family: "Monospace"
                        font.pixelSize: 12
                        font.weight: Font.Bold
                        font.letterSpacing: 1.5
                    }
                }

                Rectangle { width: 1; height: 18; color: win.borderSubtle; Layout.leftMargin: 2; Layout.rightMargin: 2 }

                // Sculpting & probe tools
                RowLayout {
                    spacing: 3
                    InstButton { label: "Probe"; keyHint: win.compactBar ? "" : "1"; tip: "Drag emitter or hydrophone; click water to pluck (1)"; implicitWidth: win.compactBar ? 48 : 62; active: ctrl.activeTool === 0; onClicked: ctrl.activeTool = 0 }
                    InstButton { label: "Wall";  keyHint: win.compactBar ? "" : "2"; tip: "Paint rigid reflective brass barrier (2)"; implicitWidth: win.compactBar ? 40 : 56; active: ctrl.activeTool === 1; onClicked: ctrl.activeTool = 1 }
                    InstButton { label: "Lens";  keyHint: win.compactBar ? "" : "3"; tip: "Paint slow-medium refractive acoustic lens (3)"; implicitWidth: win.compactBar ? 40 : 56; active: ctrl.activeTool === 2; onClicked: ctrl.activeTool = 2 }
                    InstButton { label: "Foam";  keyHint: win.compactBar ? "" : "4"; tip: "Paint anechoic absorbing foam (4)"; implicitWidth: win.compactBar ? 40 : 58; active: ctrl.activeTool === 3; onClicked: ctrl.activeTool = 3 }
                    InstButton { label: "Erase"; keyHint: win.compactBar ? "" : "5"; tip: "Erase barriers back to open medium (5)"; implicitWidth: win.compactBar ? 46 : 68; active: ctrl.activeTool === 4; onClicked: ctrl.activeTool = 4 }
                }

                Rectangle { width: 1; height: 18; color: win.borderSubtle; Layout.leftMargin: 2; Layout.rightMargin: 2 }

                // Chamber edit history
                RowLayout {
                    spacing: 3
                    InstButton { label: "Undo"; tip: "Undo last geometry edit (Ctrl+Z)"; implicitWidth: 48; enabledBtn: ctrl.canUndo; onClicked: ctrl.undo() }
                    InstButton { label: "Redo"; tip: "Redo geometry edit (Ctrl+Shift+Z)"; implicitWidth: 48; enabledBtn: ctrl.canRedo; onClicked: ctrl.redo() }
                    InstButton { label: "Clear"; tip: "Clear all drawn barriers (C)"; implicitWidth: 52; onClicked: ctrl.clearGeometry() }
                }

                Item { Layout.fillWidth: true }

                // Simulation transport
                InstButton {
                    label: ctrl.paused ? "Paused" : "Run"
                    keyHint: win.compactBar ? "" : "Spc"
                    tip: "Pause or resume wave physics (Space)"
                    liveDot: !ctrl.paused
                    dotColor: win.accentCyan
                    implicitWidth: win.compactBar ? 54 : 78
                    active: ctrl.paused
                    onClicked: ctrl.paused = !ctrl.paused
                }
                InstButton {
                    label: "Ping"
                    keyHint: win.compactBar ? "" : "P"
                    tip: "Drop a single acoustic impulse at the emitter (P)"
                    implicitWidth: win.compactBar ? 40 : 56
                    onClicked: ctrl.pingEmitter()
                }

                Rectangle { width: 1; height: 18; color: win.borderSubtle; Layout.leftMargin: 1; Layout.rightMargin: 1 }

                // Clear, unambiguous audio output state
                InstButton {
                    label: ctrl.muted ? "Muted" : "Sound"
                    keyHint: win.compactBar ? "" : "M"
                    tip: "Mute or unmute live PipeWire binaural output (M)"
                    liveDot: !ctrl.muted
                    dotColor: ctrl.audioConnected ? win.accentGreen : win.accentAmber
                    implicitWidth: win.compactBar ? 58 : 82
                    active: ctrl.muted
                    danger: true
                    onClicked: ctrl.muted = !ctrl.muted
                }
                InstButton {
                    label: "?"
                    tip: "Keyboard shortcuts & instrument guide (?)"
                    implicitWidth: 26
                    active: win.showShortcuts
                    onClicked: win.showShortcuts = !win.showShortcuts
                }
            }

            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                height: 1; color: win.borderSubtle
            }
        }

        // Main Workspace: Wave Tank + Calibrated Right Rail
        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            // Left: Live 2D Physical Acoustic Wave Tank
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                TankCanvas {
                    id: tankCanvas
                    anchors.fill: parent
                    controller: ctrl
                    vizMode: ctrl.vizMode
                    darkMode: ctrl.darkMode
                    activeTool: ctrl.activeTool
                    brushRadius: ctrl.brushRadius
                }

                // Top-left apparatus caption (clean sans-serif prose, never collides with toast)
                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.margins: 14
                    height: 24
                    width: Math.min(parent.width - 28, presetCaption.implicitWidth + 16)
                    radius: 3
                    color: win.dark ? "#D613181D" : "#E6EAE6DC"
                    border.width: 1
                    border.color: win.borderSubtle

                    Text {
                        id: presetCaption
                        anchors.centerIn: parent
                        width: parent.width - 14
                        elide: Text.ElideRight
                        color: win.textPrimary
                        font.pixelSize: 11
                        text: {
                            var notes = [
                                "Double Slit — Drag the L/R hydrophone vertically to hear silent nodal lines",
                                "Parabolic Dish — Acoustic pulses reflect onto the focal point at the hydrophone",
                                "Whispering Gallery — Sound emitted at Focus 1 re-converges at Focus 2",
                                "Acoustic Lens — Slow acrylic medium bends & focuses passing wavefronts",
                                "Doppler Orbit — Moving emitter bends pitch via real wavefront compression",
                                "Helmholtz Flask — Frequency sweep excites the cavity's resonant pitch",
                                "Blank Tank — Click to pluck ripples, or choose Wall / Lens / Foam to sculpt"
                            ]
                            return notes[ctrl.presetIndex] || notes[0]
                        }
                    }
                }

                // Bottom-left interaction hint (clamped to width so it never overflows)
                Rectangle {
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    anchors.margins: 14
                    height: 22
                    width: Math.min(parent.width - 28, hintText.implicitWidth + 14)
                    radius: 3
                    color: win.dark ? "#CC13181D" : "#DDEAE6DC"
                    border.width: 1
                    border.color: win.borderSubtle

                    Text {
                        id: hintText
                        anchors.centerIn: parent
                        width: parent.width - 12
                        elide: Text.ElideRight
                        color: win.textMuted
                        font.pixelSize: 10
                        text: {
                            if (ctrl.activeTool === 0)
                                return "Drag EMIT or L/R hydrophone · Click water to pluck · Scroll or Q/E to rotate ears"
                            if (ctrl.activeTool === 1)
                                return "Paint reflective Wall · Right-click to pluck · Esc returns to Probe"
                            if (ctrl.activeTool === 2)
                                return "Paint refractive Acoustic Lens · Right-click to pluck · Esc returns to Probe"
                            if (ctrl.activeTool === 3)
                                return "Paint absorbing Anechoic Foam · Right-click to pluck · Esc returns to Probe"
                            return "Erase barriers back to open medium · Esc returns to Probe"
                        }
                    }
                }

                // Status toast banner anchored cleanly above bottom hint (never overlaps top caption)
                Rectangle {
                    visible: ctrl.statusBanner !== ""
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: 44
                    height: 28
                    width: Math.min(parent.width - 32, bannerLabel.implicitWidth + 24)
                    radius: 3
                    color: win.dark ? "#F018222B" : "#F2F4F2EC"
                    border.width: 1
                    border.color: win.accentCyan

                    Text {
                        id: bannerLabel
                        anchors.centerIn: parent
                        width: parent.width - 16
                        horizontalAlignment: Text.AlignHCenter
                        elide: Text.ElideMiddle
                        color: win.textPrimary
                        font.family: "Monospace"
                        font.pixelSize: 11
                        text: ctrl.statusBanner
                    }
                }
            }

            Rectangle { Layout.fillHeight: true; Layout.preferredWidth: 1; color: win.borderSubtle }

            // Right: Calibrated Instrument Rail (fits cleanly at 740px height, plus visible ScrollBar)
            Rectangle {
                Layout.fillHeight: true
                Layout.preferredWidth: win.compactBar ? 256 : 284
                color: win.bgRail

                Flickable {
                    id: railFlick
                    anchors.fill: parent
                    contentHeight: railCol.implicitHeight + 18
                    clip: true
                    boundsBehavior: Flickable.StopAtBounds

                    ScrollBar.vertical: ScrollBar {
                        policy: railFlick.contentHeight > railFlick.height ? ScrollBar.AlwaysOn : ScrollBar.AsNeeded
                        width: 6
                    }

                    ColumnLayout {
                        id: railCol
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.top: parent.top
                        anchors.margins: 10
                        spacing: 6

                        // 1. Binaural Hydrophone Scope & Meters
                        SectionHeader { title: "BINAURAL HYDROPHONE" }

                        ScopeView {
                            Layout.fillWidth: true
                            Layout.preferredHeight: 66
                            controller: ctrl
                            darkMode: ctrl.darkMode
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 8

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 3
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "L"; color: win.accentCyan; font.family: "Monospace"; font.pixelSize: 10; font.bold: true }
                                    Rectangle {
                                        Layout.fillWidth: true; height: 5; radius: 2; color: win.bgControl
                                        Rectangle {
                                            readonly property real lvl: Math.min(1.0, ctrl.rmsL * 1.6)
                                            width: parent.width * lvl
                                            height: parent.height; radius: 2
                                            color: lvl > 0.92 ? win.accentRed : win.accentCyan
                                        }
                                    }
                                }
                                RowLayout {
                                    Layout.fillWidth: true
                                    Text { text: "R"; color: win.accentAmber; font.family: "Monospace"; font.pixelSize: 10; font.bold: true }
                                    Rectangle {
                                        Layout.fillWidth: true; height: 5; radius: 2; color: win.bgControl
                                        Rectangle {
                                            readonly property real lvl: Math.min(1.0, ctrl.rmsR * 1.6)
                                            width: parent.width * lvl
                                            height: parent.height; radius: 2
                                            color: lvl > 0.92 ? win.accentRed : win.accentAmber
                                        }
                                    }
                                }
                            }

                            ColumnLayout {
                                spacing: 0
                                Text { text: ctrl.hydroCoords; color: win.textPrimary; font.family: "Monospace"; font.pixelSize: 10 }
                                Text { text: "EARS " + ctrl.hydroAngleDeg + "°"; color: win.textMuted; font.family: "Monospace"; font.pixelSize: 10 }
                            }
                        }

                        // 2. Chamber Presets (with inline Reset)
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Text {
                                text: "CHAMBER PRESETS"
                                color: win.textSecondary
                                font.family: "Monospace"
                                font.pixelSize: 10
                                font.letterSpacing: 1.0
                                font.weight: Font.Bold
                            }
                            Rectangle { Layout.fillWidth: true; height: 1; color: win.borderSubtle }
                            InstButton { label: "Reset"; tip: "Reset current preset chamber (R)"; implicitWidth: 52; implicitHeight: 20; onClicked: ctrl.resetPreset() }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            rowSpacing: 3
                            columnSpacing: 4

                            InstButton { Layout.fillWidth: true; label: "Double Slit";    active: ctrl.presetIndex === 0; onClicked: ctrl.presetIndex = 0 }
                            InstButton { Layout.fillWidth: true; label: "Parabolic Dish"; active: ctrl.presetIndex === 1; onClicked: ctrl.presetIndex = 1 }
                            InstButton { Layout.fillWidth: true; label: "Whispering";     active: ctrl.presetIndex === 2; onClicked: ctrl.presetIndex = 2 }
                            InstButton { Layout.fillWidth: true; label: "Acoustic Lens";  active: ctrl.presetIndex === 3; onClicked: ctrl.presetIndex = 3 }
                            InstButton { Layout.fillWidth: true; label: "Doppler Orbit";  active: ctrl.presetIndex === 4; onClicked: ctrl.presetIndex = 4 }
                            InstButton { Layout.fillWidth: true; label: "Helmholtz";      active: ctrl.presetIndex === 5; onClicked: ctrl.presetIndex = 5 }
                            InstButton { Layout.columnSpan: 2; Layout.fillWidth: true; label: "Blank Tank"; active: ctrl.presetIndex === 6; onClicked: ctrl.presetIndex = 6 }
                        }

                        // 3. Emitter Drive
                        SectionHeader { title: "EMITTER DRIVE" }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 3
                            rowSpacing: 3
                            columnSpacing: 4

                            InstButton { Layout.fillWidth: true; label: "Tone";     tip: "Continuous pure sine wave"; active: ctrl.emitterMode === 0; onClicked: ctrl.emitterMode = 0 }
                            InstButton { Layout.fillWidth: true; label: "Chord";    tip: "Harmonic fifth + octave triad"; active: ctrl.emitterMode === 1; onClicked: ctrl.emitterMode = 1 }
                            InstButton { Layout.fillWidth: true; label: "Pulse";    tip: "Periodic acoustic pings for echoes"; active: ctrl.emitterMode === 2; onClicked: ctrl.emitterMode = 2 }
                            InstButton { Layout.fillWidth: true; label: "Sweep";    tip: "Slow frequency sweep to find resonances"; active: ctrl.emitterMode === 3; onClicked: ctrl.emitterMode = 3 }
                            InstButton { Layout.fillWidth: true; label: "Pluck";    tip: "Silent until you click water or press P"; active: ctrl.emitterMode === 4; onClicked: ctrl.emitterMode = 4 }
                            InstButton { Layout.fillWidth: true; label: "Live Mic"; tip: "Inject live PipeWire microphone into emitter"; active: ctrl.emitterMode === 5; danger: true; onClicked: ctrl.emitterMode = 5 }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Frequency"; color: win.textMuted; font.pixelSize: 11; Layout.fillWidth: true }
                                Text { text: Math.round(ctrl.frequency) + " Hz"; color: win.textPrimary; font.family: "Monospace"; font.pixelSize: 11 }
                            }
                            InstSlider {
                                Layout.fillWidth: true
                                from: 120; to: 1400; stepSize: 5; defaultValue: 560
                                value: ctrl.frequency
                                onMoved: function(v) { ctrl.frequency = v }
                            }
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Output Gain"; color: win.textMuted; font.pixelSize: 11; Layout.fillWidth: true }
                                Text { text: Math.round(ctrl.gain * 100) + "%"; color: win.textPrimary; font.family: "Monospace"; font.pixelSize: 11 }
                            }
                            InstSlider {
                                Layout.fillWidth: true
                                from: 0.0; to: 1.0; stepSize: 0.02; defaultValue: 0.55
                                value: ctrl.gain
                                onMoved: function(v) { ctrl.gain = v }
                            }
                        }

                        // Contextual Brush Size slider (shown only when sculpting tools 1-4 are active)
                        ColumnLayout {
                            visible: ctrl.activeTool >= 1
                            Layout.fillWidth: true
                            spacing: 1
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: "Brush Width"; color: win.textMuted; font.pixelSize: 11; Layout.fillWidth: true }
                                Text { text: (ctrl.brushRadius * 2.0).toFixed(0) + " cm"; color: win.textPrimary; font.family: "Monospace"; font.pixelSize: 11 }
                            }
                            InstSlider {
                                Layout.fillWidth: true
                                from: 1.0; to: 8.0; stepSize: 0.5; defaultValue: 2.6
                                value: ctrl.brushRadius
                                onMoved: function(v) { ctrl.brushRadius = v }
                            }
                        }

                        // 4. Display & Tank Physics
                        SectionHeader { title: "DISPLAY & TANK" }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            InstButton { Layout.fillWidth: true; label: "Wave";    tip: "Schlieren wave pressure (V)"; active: ctrl.vizMode === 0; onClicked: ctrl.vizMode = 0 }
                            InstButton { Layout.fillWidth: true; label: "Energy";  tip: "Standing-wave intensity & silent nodes (V)"; active: ctrl.vizMode === 1; onClicked: ctrl.vizMode = 1 }
                            InstButton { Layout.fillWidth: true; label: "Caustic"; tip: "Combined wave + standing-wave glow (V)"; active: ctrl.vizMode === 2; onClicked: ctrl.vizMode = 2 }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            InstButton {
                                Layout.fillWidth: true
                                label: ctrl.absorbingEdges ? "Edges: Open" : "Edges: Reflect"
                                tip: "Toggle absorbing open boundary vs reflective tank walls"
                                active: !ctrl.absorbingEdges
                                onClicked: ctrl.absorbingEdges = !ctrl.absorbingEdges
                            }
                            InstButton {
                                Layout.fillWidth: true
                                label: ctrl.orbitEnabled ? "Orbit: ON" : "Orbit: OFF"
                                tip: "Automatically orbit the emitter to hear real Doppler shift"
                                active: ctrl.orbitEnabled
                                onClicked: ctrl.orbitEnabled = !ctrl.orbitEnabled
                            }
                        }

                        // 5. Capture & Chamber Files
                        SectionHeader { title: "CAPTURE & EXPORT" }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            InstButton {
                                Layout.fillWidth: true
                                label: ctrl.recordLabel
                                tip: "Record live stereo hydrophone output to 48 kHz WAV"
                                active: ctrl.recording
                                danger: true
                                onClicked: ctrl.toggleRecording()
                            }
                            InstButton {
                                Layout.fillWidth: true
                                label: "Export RIR"
                                tip: "Render 1.5s stereo Room Impulse Response WAV for convolution reverbs (X)"
                                onClicked: ctrl.exportRirWav()
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 4
                            InstButton { Layout.fillWidth: true; label: "Save"; tip: "Save chamber geometry to disk (Ctrl+S)"; onClicked: ctrl.saveChamber() }
                            InstButton { Layout.fillWidth: true; label: "Load"; tip: "Load saved chamber geometry (Ctrl+O)"; onClicked: ctrl.loadChamber() }
                            InstButton { Layout.fillWidth: true; label: win.dark ? "Light UI" : "Dark UI"; tip: "Switch Darkroom / Drafting Vellum theme (T)"; onClicked: ctrl.darkMode = !ctrl.darkMode }
                        }

                        // PipeWire Live Status Footer
                        Rectangle {
                            Layout.fillWidth: true
                            Layout.topMargin: 2
                            height: 24
                            radius: 3
                            color: win.bgControl
                            border.width: 1
                            border.color: win.borderSubtle

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 8
                                anchors.rightMargin: 8
                                spacing: 6
                                Rectangle {
                                    width: 7; height: 7; radius: 4
                                    color: ctrl.audioConnected ? win.accentGreen : win.accentAmber
                                }
                                Text {
                                    text: ctrl.audioStatus
                                    color: win.textMuted
                                    font.family: "Monospace"
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                    Layout.fillWidth: true
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Keyboard Shortcut Reference Overlay (?)
    Rectangle {
        visible: win.showShortcuts
        anchors.fill: parent
        color: "#AA080B0E"
        z: 100

        MouseArea {
            anchors.fill: parent
            onClicked: win.showShortcuts = false
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(520, parent.width - 40)
            height: scCol.implicitHeight + 36
            radius: 4
            color: win.bgRail
            border.width: 1
            border.color: win.accentCyan

            MouseArea { anchors.fill: parent }

            ColumnLayout {
                id: scCol
                anchors.fill: parent
                anchors.margins: 18
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        text: "KEYBOARD INSTRUMENT CONTROLS"
                        color: win.textPrimary
                        font.family: "Monospace"
                        font.pixelSize: 12
                        font.bold: true
                        font.letterSpacing: 1.2
                        Layout.fillWidth: true
                    }
                    InstButton { label: "Esc"; implicitWidth: 42; onClicked: win.showShortcuts = false }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: win.borderSubtle }

                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    rowSpacing: 5
                    columnSpacing: 16

                    Repeater {
                        model: [
                            ["1 – 5",         "Switch tool (Probe, Wall, Lens, Foam, Erase)"],
                            ["Space",         "Pause / Resume 2D FDTD wave simulation"],
                            ["M",             "Mute / Unmute PipeWire audio output"],
                            ["P / Right-Click", "Drop acoustic impulse ping"],
                            ["V",             "Cycle display mode (Wave / Energy / Caustic)"],
                            ["Q / E or [ / ]", "Rotate binaural hydrophone ears"],
                            ["Arrow Keys",    "Fine-move hydrophone (Shift = move emitter)"],
                            ["Ctrl+Z / Y",    "Undo / Redo chamber geometry"],
                            ["Ctrl+S / O",    "Save / Load chamber geometry"],
                            ["C / R",         "Clear geometry / Reset current preset"],
                            ["X",             "Export 1.5s stereo Room Impulse Response WAV"],
                            ["T / Esc / ?",   "Toggle theme / Return to Probe / Shortcuts"]
                        ]
                        delegate: RowLayout {
                            Layout.fillWidth: true
                            Layout.columnSpan: 2
                            spacing: 12
                            Text {
                                text: modelData[0]
                                color: win.accentCyan
                                font.family: "Monospace"
                                font.pixelSize: 11
                                font.bold: true
                                Layout.preferredWidth: 130
                            }
                            Text {
                                text: modelData[1]
                                color: win.textPrimary
                                font.pixelSize: 11
                                Layout.fillWidth: true
                            }
                        }
                    }
                }
            }
        }
    }
}
