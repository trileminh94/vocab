import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 860
    height: 620
    minimumWidth: 560
    minimumHeight: 420
    visible: true
    title: "vocab"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool libraryMode: false

    Component.onCompleted: backend.startReview()

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; onActivated: Qt.quit() }
    Shortcut { sequence: "L"; context: Qt.ApplicationShortcut; onActivated: win.libraryMode = !win.libraryMode }
    Shortcut { sequence: "R"; context: Qt.ApplicationShortcut; onActivated: backend.setReminderEnabled(!backend.reminderEnabled) }
    Shortcut { sequence: "Escape"; context: Qt.ApplicationShortcut; onActivated: win.helpVisible = false }

    // Review keys: Space reveals the answer, 1 forgets, 2 remembers.
    Shortcut { sequences: ["Space"]; context: Qt.ApplicationShortcut; enabled: !win.libraryMode && !win.helpVisible
               onActivated: backend.revealed ? backend.grade("good") : backend.reveal() }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.libraryMode && backend.revealed
               onActivated: backend.grade("again") }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.libraryMode && backend.revealed
               onActivated: backend.grade("good") }
    Shortcut { sequence: "X"; context: Qt.ApplicationShortcut; enabled: win.libraryMode && list.currentIndex >= 0
               onActivated: backend.removeWord(list.model[list.currentIndex].text) }

    // Right-to-left languages mirror the window; the Translator sets the
    // application's layout direction.
    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 20

            // Header: counts, reminder state, mode hint.
            RowLayout {
                Layout.fillWidth: true
                Label {
                    text: "vocab"
                    font.pixelSize: 22
                    font.bold: true
                    color: theme.accent
                }
                Label {
                    text: qsTr("%n due", "", backend.dueCount) + " · " + qsTr("%n words", "", backend.totalCount)
                          + (translator.language ? "" : "") // re-render on language switch
                    font.pixelSize: 14
                    opacity: 0.7
                }
                Item { Layout.fillWidth: true }
                Label {
                    text: backend.reminderEnabled ? qsTr("reminders on") : qsTr("reminders off")
                    font.pixelSize: 13
                    color: backend.reminderEnabled ? theme.accent : Material.hintTextColor
                }
                Label {
                    text: "R"
                    font.pixelSize: 12
                    opacity: 0.5
                }
            }

            // ── Review mode ──────────────────────────────────────────────
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: !win.libraryMode

                // A card with the current word; the answer appears on Space.
                ColumnLayout {
                    anchors.centerIn: parent
                    width: Math.min(parent.width, 560)
                    spacing: 18
                    visible: backend.remaining > 0

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: backend.current.text ?? ""
                        font.pixelSize: 44
                        font.bold: true
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: backend.revealed ? (backend.current.meaning ?? "") : "· · ·"
                        font.pixelSize: 22
                        color: theme.accent
                        opacity: backend.revealed ? 1 : 0.4
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        visible: backend.revealed
                        text: "“" + (backend.current.context ?? "") + "”"
                        font.pixelSize: 15
                        font.italic: true
                        opacity: 0.75
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: backend.revealed ? qsTr("1 again · 2 good") : qsTr("Space to reveal")
                        font.pixelSize: 13
                        opacity: 0.5
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: qsTr("%n left", "", backend.remaining)
                        font.pixelSize: 12
                        opacity: 0.4
                    }
                }

                // Nothing left to review.
                ColumnLayout {
                    anchors.centerIn: parent
                    spacing: 10
                    visible: backend.remaining === 0
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: backend.dueCount === 0 ? qsTr("All caught up ✓") : qsTr("Session done ✓")
                        font.pixelSize: 26
                    }
                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        text: backend.dueCount === 0 ? qsTr("L to browse your words") : qsTr("L for the library, Q to quit")
                        font.pixelSize: 14
                        opacity: 0.6
                    }
                }
            }

            // ── Library mode ─────────────────────────────────────────────
            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: win.libraryMode
                clip: true
                model: backend.words
                currentIndex: model.length > 0 ? 0 : -1
                keyNavigationEnabled: true
                focus: win.libraryMode

                delegate: Item {
                    width: list.width
                    height: 64

                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: 2
                        radius: Math.min(8, theme.radius)
                        color: list.currentIndex === index ? Material.accent : "transparent"
                        opacity: list.currentIndex === index ? 0.15 : 1
                    }

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 16

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label { text: modelData.text; font.pixelSize: 17; font.bold: true }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.meaning
                                font.pixelSize: 13
                                opacity: 0.7
                                elide: Text.ElideRight
                            }
                        }
                        Label {
                            text: modelData.source
                            font.pixelSize: 11
                            opacity: 0.4
                            visible: modelData.source !== ""
                        }
                        Label {
                            text: modelData.due ? qsTr("due") : qsTr("%n reps", "", modelData.reps)
                            font.pixelSize: 12
                            color: modelData.due ? theme.accent : Material.hintTextColor
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        onClicked: list.currentIndex = index
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: list.count === 0
                    text: qsTr("No words yet — an agent will add them as you learn")
                    opacity: 0.6
                }
            }
        }
    }

    // Help overlay: every shortcut, on "?".
    Rectangle {
        anchors.fill: parent
        visible: win.helpVisible
        color: "#cc000000"
        MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }

        Rectangle {
            anchors.centerIn: parent
            width: 340
            height: helpColumn.height + 48
            radius: theme.radius
            color: "#1a1a1e"

            ColumnLayout {
                id: helpColumn
                anchors.centerIn: parent
                width: parent.width - 48
                spacing: 8

                Label { text: "vocab"; font.pixelSize: 18; font.bold: true; color: theme.accent }
                Repeater {
                    model: [
                        ["Space", qsTr("reveal answer, then mark good")],
                        ["1 / 2", qsTr("again / good")],
                        ["L", qsTr("toggle the library")],
                        ["X", qsTr("remove the selected word")],
                        ["R", qsTr("toggle reminders")],
                        ["?", qsTr("this help")],
                        ["Q", qsTr("quit")],
                    ]
                    delegate: RowLayout {
                        Layout.fillWidth: true
                        Label { text: modelData[0]; font.bold: true; Layout.preferredWidth: 64 }
                        Label { text: modelData[1]; opacity: 0.75 }
                    }
                }
            }
        }
    }
}
