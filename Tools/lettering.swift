// Run on macOS from the project root to regenerate the pre-shaped Bangla signs.
// The player needs only the rendered lettering, no installed fonts.
import AppKit

let lines = [
    "বাংলা", "আমার শহর ঢাকা", "বুড়িগঙ্গা নদী",
    "গণিত", "২ × ৫ = ১০", "৪ × ৫ = ২০",
    "ঢাকা নগর", "দূরত্ব রাখুন"
]
let atlas = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: 512, pixelsHigh: 1024,
    bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
    colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: atlas)
for (i, line) in lines.enumerated() {
    let text = line as NSString
    let font = NSFont(name: "KohinoorBangla-Semibold", size: 78) ?? NSFont.systemFont(ofSize: 78)
    let style: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: NSColor.white]
    let size = text.size(withAttributes: style)
    let scale = min(1, 500 / size.width)
    NSGraphicsContext.saveGraphicsState()
    let transform = NSAffineTransform()
    transform.translateX(by: (512-size.width*scale)/2, yBy: CGFloat(i*128)+(128-size.height*scale)/2)
    transform.scale(by: scale)
    transform.concat()
    text.draw(at: .zero, withAttributes: style)
    NSGraphicsContext.restoreGraphicsState()
}
try atlas.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath: "Unreal/Data/Media/Lettering.png"))
