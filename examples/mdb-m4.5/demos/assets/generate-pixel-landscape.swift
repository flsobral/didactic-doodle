import CoreGraphics
import Foundation
import ImageIO

let output = CommandLine.arguments.count > 1
    ? URL(fileURLWithPath: CommandLine.arguments[1])
    : URL(fileURLWithPath: "examples/mdb-m4.5/demos/assets/pixel-landscape.png")
let width = 8
let height = 8
let sky: [UInt8] = [66, 174, 230, 255]
let cloud: [UInt8] = [250, 251, 250, 255]
let sun: [UInt8] = [255, 205, 67, 255]
let grass: [UInt8] = [115, 205, 83, 255]
let hill: [UInt8] = [32, 151, 89, 255]
let colors = [sky, cloud, sun, grass, hill]
let cells: [[UInt8]] = [
    [0, 0, 0, 0, 0, 0, 2, 2],
    [0, 0, 1, 0, 0, 2, 2, 2],
    [1, 1, 1, 1, 0, 0, 2, 0],
    [0, 0, 0, 0, 0, 0, 0, 0],
    [0, 0, 3, 3, 3, 0, 0, 0],
    [0, 3, 3, 3, 3, 4, 0, 0],
    [3, 3, 3, 3, 4, 4, 4, 4],
    [4, 4, 4, 4, 4, 4, 4, 4]
]
var pixels = [UInt8](repeating: 0, count: width * height * 4)

for y in 0..<height {
    for x in 0..<width {
        let color = colors[Int(cells[y][x])]
        let offset = (y * width + x) * 4
        pixels[offset..<(offset + 4)] = color[...]
    }
}

let data = Data(pixels) as CFData
guard let provider = CGDataProvider(data: data),
      let image = CGImage(width: width, height: height,
                          bitsPerComponent: 8, bitsPerPixel: 32,
                          bytesPerRow: width * 4,
                          space: CGColorSpaceCreateDeviceRGB(),
                          bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.last.rawValue),
                          provider: provider, decode: nil,
                          shouldInterpolate: false, intent: .defaultIntent),
      let destination = CGImageDestinationCreateWithURL(output as CFURL, "public.png" as CFString, 1, nil)
else { fatalError("could not create pixel landscape PNG") }
CGImageDestinationAddImage(destination, image, nil)
guard CGImageDestinationFinalize(destination) else {
    fatalError("could not write \(output.path)")
}
print("Wrote \(output.path) (\(width)×\(height), reference-matched pixel art)")
