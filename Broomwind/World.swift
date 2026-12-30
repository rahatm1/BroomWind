import SwiftUI
import Foundation

func fract(_ x: Double) -> Double { x - floor(x) }
func clamp(_ x: Double, _ lo: Double = 0, _ hi: Double = 1) -> Double { min(hi,max(x,lo)) }

extension Ink {
    func cloud(_ x: Double, _ y: Double, _ size: Double) {
        let g = at(x,y,size)
        g.art(0xc3e5f3,[-122,0,999,-108,-13,-100,-4,-87,-14,999,-88,-28,-70,-40,-57,-36,999,-55,-51,-51,-57,-41,-56,999,-40,-107,25,-105,25,-66,999,45,-66,35,-42,47,-39,999,72,-50,81,-26,82,-18,999,100,-20,93,-9,122,-8,999,72,6,-60,10,-122,0])
        g.art(0xfffef1,[-114,-4,999,-91,-11,-86,-6,-80,-22,999,-79,-32,-66,-38,-56,-33,999,-56,-49,-49,-55,-39,-56,999,-40,-109,25,-104,25,-66,999,42,-66,35,-47,48,-38,999,60,-49,75,-33,75,-26,999,54,-38,50,-14,27,-20,999,20,-47,-4,-38,-5,-53,999,-24,-51,-12,-22,-46,-26,999,-59,-23,-51,-9,-79,-10])
        g.oval(0xffffff,86,-6,33,3,0.84)
        g.oval(0xffffff,-35,10,45,2,0.65)
    }
    func tree(_ pine: Bool, _ seed: Int) {
        box(0x503f32,-4,-62,8,64)
        if pine {
            for j in 0..<4 {
                let w = 31-Double(j)*5, y = -11-Double(j)*22
                poly(j%2==0 ? 0x13504b:0x21635a,[-w,y,0,y-58,w,y-3,11,y-7,17,y+4,-2,y-4,-14,y+2,-11,y-5])
                poly(0x59914f,[-w,y,0,y-58,-5,y-19,-14,y-15,-11,y-20])
            }
        } else {
            oval(0x215949,0,-61,40,37)
            for j in 0..<12 {
                let a = Double(j+seed)*2.4
                let x = sin(a)*30, y = -68+cos(a)*27
                oval(j < 6 ? 0x367645:0x53943d,x,y,19,19)
                oval(j < 6 ? 0x72a73e:0x9ec746,x-4,y-9,14,10)
                oval(0xc5d948,x-9,y-16,6,4)
            }
        }
    }
    func mill(_ t: Double) {
        art(0xffedb3,[-15,0,-9,-53,9,-53,17,0],1,0x7f653c)
        poly(0xcf925a,[6,-52,10,-53,18,0,5,0])
        poly(0xa83f2b,[-15,-48,0,-70,15,-48])
        box(0x483039,-4,-13,7,13)
        box(0x483039,-3,-33,5,7)
        for i in 0..<4 {
            let g = at(0,-48,1,t*0.45+0.62+Double(i)*Double.pi/2)
            g.line(0x64413a,2,[0,0,0,-48])
            g.art(0xfff3ca,[0,-14,7,-16,9,-46,0,-48],0.9,0x684f3c)
            for j in 1...4 { let y = -16-Double(j)*6; g.line(0xa68451,0.65,[1,y,7,y]) }
        }
        oval(0x523532,0,-48,4,4)
    }
    func train(_ t: Double) {
        for i in 0..<13 {
            let u = fract(Double(i)/13+t*0.29)
            oval(0xfffeed,-36-u*132,-32-u*42+sin(Double(i)*6.8)*5,6+u*16,7+u*11,1-u*0.85)
        }
        for i in 1...4 {
            let x = -Double(i)*68-10
            box(0x85372c,x,-24,64,21)
            box(0x2a2939,x-1,-27,66,4)
            box(0xeca74e,x,-9,64,2)
            for j in 0..<6 { box(0xffdf88,x+4+Double(j)*10,-21,6,8) }
        }
        box(0x242537,-77,-16,72,14)
        box(0x363448,-70,-32,21,28)
        box(0xffcc60,-64,-27,10,9)
        box(0x242537,-74,-34,29,4)
        box(0x242537,-55,-24,46,21)
        box(0x383749,-49,-22,39,4)
        box(0x292738,-24,-36,9,14)
        box(0x292738,-27,-38,15,4)
        box(0xffc85a,-17,-16,7,6)
        box(0xca4328,-77,-6,73,4)
        for i in 0..<5 { oval(0x231f30,-15-Double(i)*13,-2,5,5) }
    }
    func sky(_ t: Double, _ offset: Double, _ height: Double) {
        wash(0x1178cb,0x5ccaf4,-height,-height*0.36)
        wash(0x5ccaf4,0xfff2bb,-height*0.36,12)
        let breeze = sin(t*0.12)*13
        cloud(-154+breeze,-height*0.61,0.62)
        cloud(211+breeze,-height*0.49,1.03)
        cloud(-174+breeze,-height*0.26,1.46)
        cloud(123+breeze,-height*0.22,0.9)
        cloud(-20+breeze,-height*0.29,0.39)
        for j in 0..<3 {
            let g = at(offset*Double(j+1)*0.06,0)
            var points:[Double] = [-730,10]
            for i in -35...35 {
                let k = Double(i)
                let a = Double(j)*2.5
                let y = -73+Double(j)*23+sin(k*0.23+a)*24+sin(k*0.62+a)*9+sin(k*2.31)*4
                points += [k*19,y]
            }
            points += [730,10]
            g.poly([0x80b7c5,0x5599a2,0x357f79][j],points)
        }
        for j in 0..<6 {
            let g = at(60+Double(j)*17+sin(t*0.34)*25,-height*0.42+sin(Double(j)*3.8)*19,1-Double(j)*0.085)
            let lift = -4+sin(t*3+Double(j))*2
            g.pen(0x265076,1.6,[-7,lift,999,-2,-3,0,1,0,1,999,0,0,3,-4,7,lift-2])
        }
    }

    func land(_ t: Double, _ progress: Double, _ travel: Double, _ offset: Double, _ bottom: Double, _ span: Double) {
        let bridge = clamp(min((progress-0.29)*12,(0.72-progress)*12))
        let woods = clamp((progress-0.61)*11)
        wash(woods>0.9 ? 0x67975a:0xb4cf44,0x326b39,0,bottom*0.8)
        wash(0x326b39,0x134c37,bottom*0.8,bottom+8)
        if woods < 1 {
            let far = at(offset*0.22,1)
            far.box(0x67514b,-690,-21,1380,5)
            for i in -8...8 {
                let x = Double(i)*42
                far.art(0xa17b58,[x,-17,x+42,-17,x+42,0,x+37,0,999,x+36,-20,x+6,-20,x+5,0,x,0])
            }
            far.at(-185+fract(0.03*t+0.80)*410,-22,-0.51,0,0.51).train(t)
            far.at(-112,-1,1.12).mill(t)
            for j in 0..<4 {
                let x = 94+Double(j)*31
                far.box(0xffdf94,x,-14,30,16)
                far.poly(0xaf3e26,[x-4,-14,x+5,-26,x+28,-26,x+34,-14])
                far.box(0x60403b,x+9,-10,6,12)
            }
        }
        for j in -9...9 {
            if abs(j)>1 {
                let shrub = at(Double(j)*27+offset*0.32,6,0.18+0.09*sin(Double(j)*1.7)+woods*0.43)
                if woods > 0.5 {
                    shrub.poly(0x154f43,[0,-118,30,0,-30,0])
                } else {
                    shrub.oval(0x386f3a,0,-34,48,43)
                    shrub.oval(0x73a23c,-10,-50,32,29)
                }
            }
        }
        if woods > 0.4 {
            box(0x104554,-850,-bottom,1700,bottom,woods*0.30)
        }
        // Project a strip of track toward the camera.
        let cx = offset
        let lane = at(0,0)
        lane.poly(0xd9ae69,[-4,0,4,0,cx+bottom*0.39,bottom,cx-bottom*0.39,bottom])
        for dir in [-1.0,1.0] {
            lane.poly(0xffdc92,[0,0,cx+dir*bottom*0.12,bottom,cx+dir*bottom*0.32,bottom])
            lane.poly(0x88a23d,[0,0,cx+dir*bottom*0.055,bottom,cx,bottom])
        }
        for j in 0..<24 {
            let f = fract(Double(j)*0.618+travel*0.09)
            let z = 1/(1+15*(1-f))
            let x = z*(cx+bottom*sin(35.4*Double(j))*0.375)
            oval(j%2==0 ? 0xad8048:0xffefb6,x,z*bottom,7*z,2*z)
        }
        if woods > 0 {
            box(0x0c4343,-850,0,1700,bottom,woods*0.53)
        }
        if bridge > 0 {
            let rail = at(-33,0,bridge,0,1)
            rail.poly(0x684636,[-5,0,5,0,155+cx,bottom,-415+cx,bottom])
            for j in 0..<19 {
                let f = fract(Double(j)/19+travel*0.1)
                let z = 1/(1+22*(1-f))
                rail.line(0x412f2d,z*16,[z*(-390+cx),z*bottom,z*(140+cx),z*bottom])
            }
            for x in [-296.0,56.0] { rail.line(0xdbc9a7,4,[0,0,cx+x,bottom]) }
            let z = clamp((progress-0.31)*3.2)*1.45
            if z > 0 {
                for i in (0..<10).reversed() {
                    let s = 1/(1/z+Double(i)*0.68)
                    let farS = 1/(1/z+(Double(i)+0.93)*0.68)
                    let x = cx-130
                    let top = bottom-139*bridge
                    // Roof and carriage sides taper to the same vanishing point as the rails.
                    for d in [-1.0,1.0] {
                        let edge = x+d*90
                        rail.poly(0x803936,[edge*s,top*s,edge*farS,top*farS,edge*farS,bottom*farS,edge*s,bottom*s])
                    }
                    rail.poly(0x43394b,[(x-98)*s,top*s,(x-98)*farS,top*farS,(x+98)*farS,top*farS,(x+98)*s,top*s])
                    rail.poly(0x726071,[(x-67)*s,top*s,(x-67)*farS,top*farS,(x+57)*farS,top*farS,(x+57)*s,top*s])
                    let engine = rail.at(x*s,bottom*s,s*2.35*bridge)
                    engine.box(0x302938,-39,-55,78,53)
                    engine.box(0x9a412f,-35,-48,70,39)
                    engine.box(0x332839,-42,-59,84,7)
                    engine.box(0xffcd71,-25,-40,15,17)
                    engine.box(0xffcd71,10,-40,15,17)
                    engine.box(0x302938,-38,-12,76,4)
                    if i == 9 {
                        engine.box(0x31313a,-10,-78,20,22)
                        for j in 0..<13 {
                            let p = fract(Double(j)/13+t*0.41)
                            engine.oval(0xfffdf2,-p*95,-84-p*115,14+p*30,14+p*28,1-p)
                        }
                    }
                }
            }
        }
        for j in 0..<12 {
            let seed = j-Int(floor(travel))
            let f = fract((Double(j)+fract(travel))/12)
            let y = 1/(1.0/510+(1-f)*0.029)
            let s = y/151
            let mid = cx*y/bottom
            for d in [-1.0,1.0] {
                let x = mid+d*y*0.6
                if d < 0 && bridge>0.02 { continue }
                if abs(x)>span+70 && j>8 { continue }
                if (seed+300)%3==1 || (woods>0 && (seed+300)%2==0) {
                    let tx = mid+d*y*(1.35+0.38*sin(Double(seed)*7)-woods*0.39)
                    if abs(tx)<span+110*s {
                        let trunk = at(tx,y,s*(1.7+woods*1.7))
                        if progress < 0 || woods > 0.1 { trunk.tree(woods>0.1,seed) }
                        else {
                            trunk.box(0x534434,-4,-60,8,61)
                            trunk.oval(0x245d42,0,-61,43,37)
                            trunk.oval(0x518833,-7,-78,37,34)
                            trunk.oval(0x96ba37,-21,-88,19,18)
                        }
                    }
                }
                if bridge<0.02 && woods<0.1 {
                    line(0x504235,6*s,[x,y+2*s,x-d*3*s,y-44*s])
                    line(0xb08b59,2*s,[x-d*s,y-39*s,x,y-4*s])
                }
                if (j < 4 || woods>0.8) && progress >= 0 { continue }
                for k in 0..<(progress < 0 ? 9:4) {
                    let a = Double(seed*13+k)
                    let xx = mid+d*y*(0.4+0.6*fract(sin(a*7.35)*361))
                    if abs(xx)>span+10 {continue}
                    let yy = y*(1+0.18*sin(a*17))
                    let g = at(xx,yy,s*(1+0.43*sin(a)))
                    if progress >= 0 && s < 1 {
                        g.oval([0xfffce4,0xffcf22,0xff462a,0xfffce4][k],2,-14,5,3)
                        continue
                    }
                    g.poly(0x5c922e,[-1,2,-6,-13,0,-6,3,-19,3,-1])
                    g.line(0x386729,1,[0,1,2,-14])
                    g.oval([0xfffce4,0xffcf22,0xff462a,0xfffce4,0xfc3524][k%5],2,-14,k%3==2 ? 5:3,2.5)
                    g.oval(0xfbae23,2,-14,1,1)
                }
            }
        }
        if bridge<0.02 && woods<0.1 {
            for d in [-1.0,1.0] {
                for y in [0.76,0.91] {
                    let x = cx+bottom*d*0.6
                    poly(0x574031,[0,0,x,bottom*y,x,bottom*(y+0.036)])
                    poly(0xb38b56,[0,0,x,bottom*y,x,bottom*(y+0.01)])
                }
            }
        }
    }
}
