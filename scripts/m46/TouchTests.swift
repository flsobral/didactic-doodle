// SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda.
// SPDX-License-Identifier: LGPL-2.1-only
import XCTest
import UIKit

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

    func expectLandscape(_ expected: Bool) {
        let deadline = Date().addingTimeInterval(6)
        repeat {
            let frame = app.windows.firstMatch.frame
            if !frame.isEmpty && (frame.width > frame.height) == expected {
                usleep(400000)
                return
            }
            usleep(100000)
        } while Date() < deadline
        XCTFail("Unexpected window geometry \(app.windows.firstMatch.frame)")
    }

    func testScenes() {
        continueAfterFailure = false
        app.launch()
        XCTAssertTrue(app.wait(for: .runningForeground, timeout: 10))
        expectLandscape(false)
        sleep(2)
        sequence()
        sleep(2)
        device.press(.home)
        sleep(1)
        app.activate()
        expectLandscape(false)
        sequence()
        app.terminate()
    }

    func sequence() {
        save("selector")
        point(0.5, 0.42).tap()
        expectLandscape(false)
        save("quotes-list")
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
        expectLandscape(true)
        save("dashboard")
        point(0.24, 0.83).tap()
        point(0.5, 0.83).tap()
        point(0.75, 0.83).tap()
        save("dashboard-reset")
        point(0.24, 0.83).tap()
        point(0.5, 0.5).press(forDuration: 0.9)
        expectLandscape(false)
        save("selector-after-dashboard")
        point(0.5, 0.69).tap()
        expectLandscape(true)
        save("gallery")
        point(0.77, 0.07).tap()
        point(0.69, 0.07).tap()
        point(0.35, 0.085).tap()
        save("gallery-input")
        point(0.77, 0.07).tap()
        sleep(1)
        point(0.5, 0.5).press(forDuration: 0.9)
        expectLandscape(false)
        save("selector-after-gallery")
    }

    func testTransitions() {
        continueAfterFailure = false
        app.launch()
        expectLandscape(false)
        for i in 0..<20 {
            point(0.5, i % 2 == 0 ? 0.56 : 0.69).tap()
            expectLandscape(true)
            point(0.5, 0.5).press(forDuration: 0.9)
            expectLandscape(false)
        }
        save("after-transitions")
        app.terminate()
    }

    func testDirections() {
        continueAfterFailure = false
        app.launchArguments = ["-scene", "dashboard"]
        app.launch()
        expectLandscape(true)
        defer { device.orientation = .portrait }
        for (direction, name) in [(UIDeviceOrientation.landscapeLeft, "device-left"),
                                  (.landscapeRight, "device-right")] {
            device.orientation = direction
            sleep(1)
            expectLandscape(true)
            save(name)
        }
        point(0.5, 0.5).press(forDuration: 0.9)
        expectLandscape(false)
        save("direction-return")
        app.terminate()
    }

    func testLifecycle() {
        app.launchArguments = ["-scene", "gallery", "-orientation", "free"]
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
