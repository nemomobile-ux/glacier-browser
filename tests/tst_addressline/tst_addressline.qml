// SPDX-FileCopyrightText: 2026 Nemo Mobile contributors
// SPDX-License-Identifier: GPL-2.0-only

import QtQuick
import QtTest

import Nemo

import "../../src/qml/components"

// Theme icons are white files: the back and lock icons ask for them in the text color, so they show in a light theme
TestCase {
    id: testCase
    name: "AddressLine"
    width: 360
    height: 100
    when: windowShown
    visible: true

    Component {
        id: lineComponent
        AddressLine {
            canGoBack: true
            secure: true
        }
    }

    // The Image child that shows the given theme icon, with or without a color after "?"
    function iconImage(item, icon) {
        for (const child of item.children) {
            if (child.source !== undefined && child.source.toString().startsWith(icon)) {
                return child
            }
            const image = iconImage(child, icon)
            if (image) {
                return image
            }
        }
        return null
    }

    function test_iconsInTextColor_data() {
        return [
            {tag: "back", icon: "image://theme/angle-left"},
            {tag: "lock", icon: "image://theme/lock"}
        ]
    }

    function test_iconsInTextColor(data) {
        const line = createTemporaryObject(lineComponent, testCase)
        const image = iconImage(line, data.icon)
        verify(image.visible)
        compare(image.source.toString(), data.icon + "?" + Theme.textColor)
    }
}
