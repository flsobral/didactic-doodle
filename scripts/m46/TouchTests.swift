// SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
// SPDX-License-Identifier: LGPL-2.1-only
import XCTest

final class TouchTests: XCTestCase {
    let app = XCUIApplication(bundleIdentifier: "com.amalgam.mdb.showcase")
    let device = XCUIDevice.shared

    func point(_ x: CGFloat, _ y: CGFloat) -> XCUICoordinate {
        app.coordinate(withNormalizedOffset: CGVector(dx: x, dy: y))
    }

    func save(_ name: String) {
        let shot = XCTAttachment(screenshot: XCUIScreen.main.screenshot())
        shot.name = name
        shot.lifetime = .keepAlways
        add(shot)
    }

    func testScenes() {
        continueAfterFailure = false
        device.orientation = .portrait
        app.launch()
        XCTAssertTrue(app.wait(for: .runningForeground, timeout: 10))
        save("selector")
        point(0.5, 0.42).tap()
        point(0.44, 0.35).tap()
        sleep(1)
        save("coffee")
        point(0.45, 0.15).tap()
        sleep(1)
        save("dismissed")
        point(0.89, 0.17).tap()
        save("menu")
        point(0.6, 0.30).tap()
        sleep(1)
        save("menu-choice")
        point(0.45, 0.15).tap()
        point(0.5, 0.5).press(forDuration: 0.9)
        point(0.5, 0.56).tap()
        device.orientation = .landscapeLeft
        sleep(1)
        point(0.24, 0.83).tap()
        point(0.5, 0.83).tap()
        point(0.75, 0.83).tap()
        save("dashboard-reset")
        point(0.24, 0.83).tap()
        point(0.5, 0.5).press(forDuration: 0.9)
        device.orientation = .portrait
        sleep(1)
        point(0.5, 0.69).tap()
        device.orientation = .landscapeLeft
        sleep(1)
        save("gallery")
        point(0.77, 0.07).tap()
        point(0.69, 0.07).tap()
        point(0.35, 0.085).tap()
        save("gallery-input")
        point(0.77, 0.07).tap()
        device.orientation = .portrait
        app.terminate()
    }

    func testTransitions() {
        device.orientation = .portrait
        app.launch()
        for i in 0..<21 {
            point(0.5, [0.42, 0.56, 0.69][i % 3]).tap()
            point(0.5, 0.5).press(forDuration: 0.9)
        }
        save("after-transitions")
        app.terminate()
    }

    func testLifecycle() {
        app.launchArguments = ["-scene", "gallery"]
        app.launch()
        for i in 0..<20 {
            device.orientation = i % 2 == 0 ? .landscapeLeft : .portrait
            device.press(.home)
            XCTAssertTrue(app.wait(for: .runningBackground, timeout: 3) || app.state == .runningBackgroundSuspended)
            app.activate()
            XCTAssertTrue(app.wait(for: .runningForeground, timeout: 6))
            sleep(1)
        }
        save("resumed")
        app.terminate()
    }
}
