import SwiftUI
import Foundation

func rgb(_ h: Int, _ a: Double = 1) -> Color {
    Color(red: Double((h >> 16) & 255)/255, green: Double((h >> 8) & 255)/255, blue: Double(h & 255)/255, opacity: a)
}
struct Ink {
    var c: GraphicsContext
    init(_ context: GraphicsContext) { c = context }
    func at(_ x: Double, _ y: Double, _ s: Double = 1, _ angle: Double = 0, _ sy: Double? = nil) -> Ink {
        var n = self
        n.c.translateBy(x: x, y: y)
        if angle != 0 { n.c.rotate(by: .radians(angle)) }
        n.c.scaleBy(x: s, y: sy ?? s)
        return n
    }
    func oval(_ h: Int, _ x: Double, _ y: Double, _ w: Double, _ r: Double, _ a: Double = 1) {
        c.fill(Path(ellipseIn: CGRect(x:x-w,y:y-r,width:w*2,height:r*2)),with:.color(rgb(h,a)))
    }
    func box(_ h: Int, _ x: Double, _ y: Double, _ w: Double, _ r: Double, _ a: Double = 1) {
        c.fill(Path(CGRect(x:x,y:y,width:w,height:r)),with:.color(rgb(h,a)))
    }
    func wash(_ h: Int, _ k: Int, _ y: Double, _ bottom: Double) {
        c.fill(Path(CGRect(x:-900,y:y,width:1800,height:bottom-y)),with:.linearGradient(Gradient(colors:[rgb(h),rgb(k)]),startPoint:CGPoint(x:0,y:y),endPoint:CGPoint(x:0,y:bottom)))
    }
    func draw(_ p: Path, _ h: Int, _ width: Double = 0, _ a: Double = 1) {
        if width > 0 {
            c.stroke(p,with:.color(rgb(h,a)),style:StrokeStyle(lineWidth:width,lineCap:.round,lineJoin:.round))
        } else { c.fill(p,with:.color(rgb(h,a))) }
    }
    func line(_ h: Int, _ width: Double, _ pts: [Double], _ a: Double = 1) {
        var p = Path()
        p.move(to:CGPoint(x:pts[0],y:pts[1]))
        for i in stride(from:2,to:pts.count,by:2) { p.addLine(to:CGPoint(x:pts[i],y:pts[i+1])) }
        draw(p,h,width,a)
    }
    func poly(_ h: Int, _ pts: [Double], _ a: Double = 1) { line(h,0,pts,a) }
}

extension Ink {
    // Compact vector contours. 999 begins a cubic segment, 998 moves the pen.
    func contour(_ v: [Double]) -> Path {
        var p = Path()
        var i = 0
        func next() -> CGPoint {
            defer { i += 2 }
            return CGPoint(x:v[i], y:v[i+1])
        }
        p.move(to: next())
        while i < v.count {
            if v[i] == 999 {
                i += 1
                let a = next(), b = next(), end = next()
                p.addCurve(to:end, control1:a, control2:b)
            } else if v[i] == 998 {
                i += 1
                p.move(to:next())
            } else { p.addLine(to:next()) }
        }
        return p
    }
    func art(_ h: Int, _ v: [Double], _ width: Double = 0, _ edge: Int = 0x302439) {
        let p = contour(v)
        if width > 0 { var rim = p; rim.closeSubpath(); draw(rim,edge,width*2) }
        draw(p,h)
    }
    func pen(_ h: Int, _ width: Double, _ v: [Double], _ opacity: Double = 1) {
        draw(contour(v),h,width,opacity)
    }
    func glint(_ x: Double, _ y: Double, _ r: Double) {
        let g = at(x,y,r)
        g.poly(0xfffbd4,[0,-1,0.21,-0.21,0.76,0,0.21,0.18,0,1,-0.21,0.18,-0.76,0,-0.21,-0.21])
    }
    func star() {
        let p = contour([0,-14,4,-5,14,-4,7,3,9,13,0,8,-9,13,-7,3,-14,-4,-4,-5,0,-14])
        draw(p,0xa84b1e,5)
        draw(p,0xfff9b9,3)
        draw(p,0xffca33)
        poly(0xff9126,[-9,13,0,1,9,13,0,8])
        poly(0xfff997,[-13,-4,-3,-5,0,-13,0,0])
    }
}
