// swift Tools/interface.swift from the repository root. Tile order matches InterfaceArt.h.
import AppKit

let atlas = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: 1536, pixelsHigh: 1792,
    bitsPerSample: 8, samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
    colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
NSGraphicsContext.current = NSGraphicsContext(bitmapImageRep: atlas)
let ctx = NSGraphicsContext.current!.cgContext
ctx.scaleBy(x: 4, y: 4)
let ink = 0x2b2941, milk = 0xfff3d9, white = 0xfffdf5, mango = 0xffb63e, red = 0xf76b53
let rose = 0xd8404c, mint = 0xc1efda, teal = 0x116354, leaf = 0x32a678, lime = 0xbada7a
let sky = 0x9dd9f0, river = 0x39779d, purple = 0xc5aded, peach = 0xffceb1, chai = 0xab6043
func color(_ hex: Int) -> NSColor {
    NSColor(deviceRed: CGFloat(hex >> 16)/255, green: CGFloat((hex >> 8)&255)/255,
            blue: CGFloat(hex&255)/255, alpha: 1)
}
func paint(_ path: NSBezierPath, _ fill: Int?, _ stroke: Int, _ width: CGFloat) {
    if let fill { color(fill).setFill(); path.fill() }
    if width > 0 {
        path.lineJoinStyle = .round
        path.lineCapStyle = .round
        path.lineWidth = width
        color(stroke).setStroke()
        path.stroke()
    }
}
func box(_ x: CGFloat, _ y: CGFloat, _ w: CGFloat, _ h: CGFloat, _ r: CGFloat, _ fill: Int, _ width: CGFloat = 3) {
    paint(NSBezierPath(roundedRect: NSRect(x: x,y: y,width: w,height: h), xRadius: r,yRadius: r), fill, ink, width)
}
func dot(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat, _ fill: Int, _ width: CGFloat = 0) {
    paint(NSBezierPath(ovalIn: NSRect(x: x-r,y: y-r,width: r*2,height: r*2)), fill, ink, width)
}
func path(_ p: [CGFloat], _ fill: Int?, _ stroke: Int = ink, _ width: CGFloat = 3) {
    let b = NSBezierPath()
    b.move(to: NSPoint(x:p[0],y:p[1]))
    for i in stride(from: 2, to:p.count, by:2) { b.line(to:NSPoint(x:p[i],y:p[i+1])) }
    if fill != nil { b.close() }
    paint(b, fill, stroke, width)
}
func flower(_ x: CGFloat, _ y: CGFloat, _ r: CGFloat) {
    for i in 0..<6 {
        let a = CGFloat(i) * .pi / 3
        dot(x+r*cos(a), y+r*sin(a), r*0.72, rose)
    }
    dot(x,y,r*0.75,mango)
}
func pin() {
    let b = NSBezierPath()
    b.move(to: NSPoint(x:32,y:57))
    b.curve(to:NSPoint(x:32,y:5), controlPoint1:NSPoint(x:-1,y:57), controlPoint2:NSPoint(x:12,y:24))
    b.curve(to:NSPoint(x:32,y:57), controlPoint1:NSPoint(x:52,y:24), controlPoint2:NSPoint(x:65,y:57))
    paint(b,mango,ink,4)
    dot(32,37,9,milk,3)
    path([20,43,23,47,28,49],nil,white,3)
}
for tile in 0..<24 {
    ctx.saveGState()
    ctx.translateBy(x: CGFloat(tile%6*64), y: CGFloat(448-(tile/6+1)*64))
    switch tile {
    case 0: // Folded map
        path([5,11,7,44,24,50,40,44,57,49,59,15,41,9,23,15],mint)
        path([23,16,24,48,40,43,41,11],lime,ink,1.5)
        path([10,20,23,27,43,21,55,28],nil,river,5)
        ctx.translateBy(x:10,y:16); ctx.scaleBy(x:0.71,y:0.71); pin()
    case 1:
        box(19,12,39,30,11,red)
        path([40,16,52,6,52,17],red,red,1)
        box(5,22,43,33,12,white)
        path([11,26,11,15,23,25],white,white,1)
        for x in [16,27,38] { dot(CGFloat(x),38,3,teal) }
    case 2:
        box(6,13,49,35,7,chai)
        path([11,38,13,51,45,58,48,34],lime)
        dot(31,46,5,leaf)
        box(6,8,50,32,7,red)
        path([12,34,48,34],nil,milk,2)
        box(37,17,22,15,7,mango)
        dot(45,24.5,3,ink)
    case 3:
        for x: CGFloat in [14,40] { box(x,5,10,15,4,ink) }
        box(10,12,44,45,10,mango)
        box(15,29,34,17,4,sky)
        path([32,30,32,45],nil)
        path([19,33,24,40],nil,white,3)
        box(23,50,18,3,1,red,0)
        box(10,13,44,11,4,leaf,0)
        for x: CGFloat in [18,46] { dot(x,20,4,white,2) }
        path([27,20,37,20],nil)
    case 4:
        box(21,38,22,17,5,milk)
        box(6,9,52,36,7,chai)
        box(6,21,52,24,7,red)
        for x: CGFloat in [16,40] { box(x,17,8,10,2,mango,2) }
        path([13,38,24,38],nil,peach,3)
    case 5: // Scalloped shop canopy
        box(11,9,42,36,4,milk)
        box(19,10,12,20,2,teal)
        box(36,18,11,12,2,sky,2)
        path([6,39,13,54,51,54,58,39],red)
        for j in 0..<5 {
            let x = CGFloat(j)*10.4
            let c = j%2 == 0 ? red : milk
            path([7+x,39,14+x*0.7,52,21+x*0.7,52,16+x,39],c,c,1)
            box(6+x,33,10.4,9,5,c,1.6)
        }
    case 6:
        box(8,7,48,45,7,white)
        box(8,37,48,15,5,red,2.5)
        for x: CGFloat in [19,45] { box(x-2,45,5,13,2,mango,2) }
        for x: CGFloat in [19,32,45] { dot(x,29,3,teal); dot(x,18,3,teal) }
        flower(32,18,4)
    case 7:
        box(17,31,27,21,5,mango)
        box(5,12,54,33,8,teal)
        box(7,31,50,12,4,milk,0)
        dot(32,27,14,white,3)
        dot(32,27,10,river,2)
        dot(29,31,4,white)
        dot(50,37,3,red)
    case 8:
        box(12,6,40,52,7,rose)
        box(16,10,35,47,6,peach,2)
        for y: CGFloat in [18,32,46] { box(7,y-3,12,6,3,mango,2) }
        dot(34,38,8,red,2)
        box(22,18,24,12,6,teal,2)
    case 9:
        box(12,9,40,32,5,milk)
        path([5,34,32,57,59,34,51,29,32,45,13,29],red)
        box(25,10,14,21,3,teal)
        dot(35,20,2,mango)
    case 10:
        box(22,39,20,18,6,milk)
        box(10,7,44,44,13,red)
        box(15,11,34,20,6,mango)
        flower(32,40,4)
        path([22,24,42,24],nil,chai,2)
        dot(24,21,2,white)
    case 11:
        for i in 0..<8 {
            ctx.saveGState()
            ctx.translateBy(x:32,y:32); ctx.rotate(by:CGFloat(i) * .pi/4)
            box(-6,13,12,13,3,sky)
            ctx.restoreGState()
        }
        dot(32,32,20,sky,2)
        dot(32,32,10,milk,3)
    case 12:
        box(15,5,34,54,8,leaf)
        box(19,14,26,38,5,milk,2)
        flower(32,33,6)
        dot(32,9.5,2,white)
    case 13:
        path([21,26,45,50,56,39,50,33,46,37,41,32,45,28,39,22,33,28,26,21],mango)
        dot(19,19,14,mango,3)
        dot(19,19,6,white,2)
    case 14:
        path([20,53,26,53,32,46,38,53,44,53,59,39,51,28,45,32,45,9,19,9,19,32,13,28,5,39],leaf)
        path([24,16,40,16],nil,mango)
        flower(34,32,5)
    case 15: pin()
    case 16:
        box(36,18,22,22,9,milk)
        box(9,11,37,33,12,milk)
        box(6,7,44,6,3,sky,2)
        flower(28,27,6)
        for x: CGFloat in [21,33] { path([x,49,x-2,53,x,58],nil,chai) }
    case 17:
        dot(31,33,25,mint,3)
        dot(31,33,20,milk,2)
        dot(36,37,11,white)
        dot(36,37,6,mango)
        for (x,y) in [(19,30),(25,22),(34,19)] { dot(CGFloat(x),CGFloat(y),4,chai) }
        path([21,42,18,37,28,27,40,25],nil,leaf,4)
    case 18:
        box(8,6,48,38,4,red)
        box(5,33,54,12,4,mango)
        box(27,7,10,37,1,milk,2)
        for x: CGFloat in [23,41] { dot(x,51,8,red,2) }
        dot(32,47,6,mango,2)
    case 19:
        box(9,6,45,52,6,teal)
        box(12,9,40,10,4,milk,2)
        box(9,16,45,42,6,sky)
        box(16,18,4,38,2,river,0)
        flower(36,38,7)
    case 20:
        path([9,12,12,39,22,49,17,56,47,56,42,49,52,39,55,12,44,7,20,7],milk)
        path([20,48,44,48],nil,red,5)
        flower(32,26,9)
    case 21:
        dot(32,32,26,mango,3)
        dot(32,32,19,milk,2)
        path([32,46,32,32,42,25],nil,ink,4)
    case 22:
        box(10,12,44,40,6,river)
        box(17,32,28,20,2,milk)
        box(35,38,5,10,1,ink,0)
        box(19,12,26,15,3,mint)
    default:
        dot(32,32,25,milk,3)
        flower(32,32,12)
    }
    ctx.restoreGState()
}
let words = ["মানচিত্র","বার্তা","মানিব্যাগ","যাতায়াত","কাজ","বাজার","দিনপঞ্জি","ক্যামেরা","পরিচিতি",
             "বাসা","ব্যাগ","সেটিংস","ফোন","চাবি","পোশাক","ঢাকা","চা","খাবার"]
for (i, word) in words.enumerated() {
    let font = NSFont(name: "KohinoorBangla-Semibold", size: 20)!
    let style: [NSAttributedString.Key: Any] = [.font: font, .foregroundColor: color(ink)]
    let text = word as NSString
    let size = text.size(withAttributes: style)
    precondition(size.width < 126)
    text.draw(at: NSPoint(x:CGFloat(i%3*128+64)-size.width/2,
                          y:CGFloat(176-i/3*32)-size.height/2), withAttributes:style)
}
try atlas.representation(using: .png, properties: [:])!.write(to: URL(fileURLWithPath:"Unreal/Data/Art/Interface.png"))
