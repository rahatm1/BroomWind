import SwiftUI
import Foundation
#if os(iOS)
import UIKit
#endif

@main struct Broomwind: App {
    var body: some Scene { WindowGroup { Flight() } }
}

struct Field {
    let width: Double
    let height: Double
    let unit: Double
    let h: Double
    let half: Double
    let horizon: Double
    var reachX: Double { half*0.72 }
    var reachY: Double { min(half*0.93,h*0.31) }
    init(_ size: CGSize) {
        width = size.width
        height = size.height
        unit = max(0.001,min(width/390,height/630))
        h = height/unit
        half = width/(2*unit)
        horizon = h*0.437
    }
}

struct Flight: View {
    @State private var screen = Screen.home
    @State private var run = Run()
    @State private var clock = 0.0
    @State private var best = 0
    @State private var previous: CGSize = .zero
    #if os(iOS)
    @Environment(\.scenePhase) private var scenePhase
    #endif

    var body: some View {
        ZStack {
            LinearGradient(colors:[rgb(0x1178cb),rgb(0x16603c)],startPoint:.top,endPoint:.bottom).ignoresSafeArea()
            GeometryReader { geo in
                let field = Field(geo.size)
                ZStack {
                    Canvas { context, _ in
                        paint(Ink(context),field)
                    }
                    if screen == .home {
                        home(field)
                    } else if screen == .flying {
                        VStack(spacing:0) {
                            hud
                            Color.black.opacity(0.01)
                            .contentShape(Rectangle())
                            .gesture(DragGesture(minimumDistance:0).onChanged { value in
                                if screen == .flying {
                                    let dx = Double(value.translation.width-previous.width)
                                    let dy = Double(value.translation.height-previous.height)
                                    run.goalX = clamp(run.goalX+dx*1.32/(field.unit*field.reachX),-1,1)
                                    run.goalY = clamp(run.goalY+dy*1.32/(field.unit*field.reachY),-1,1)
                                    previous = value.translation
                                }
                            }.onEnded { _ in previous = .zero })
                            .overlay(tip.allowsHitTesting(false))
                        }
                    } else {
                        panel
                    }
                }
                .frame(width:geo.size.width,height:geo.size.height)
                .clipped()
            }
        }
        .task {
            #if os(iOS)
            best = UserDefaults.standard.integer(forKey:"highScore")
            #endif
            var previousTime = Date().timeIntervalSince1970
            while !Task.isCancelled {
                try? await Task.sleep(nanoseconds: 16_000_000)
                let now = Date().timeIntervalSince1970
                let dt = clamp(now-previousTime,0.001,0.125)
                previousTime = now
                update(dt)
            }
        }
        #if os(iOS)
        .onChange(of:scenePhase) { phase in
            if phase != .active && screen == .flying { screen = .paused; previous = .zero }
        }
        #endif
    }

    func update(_ dt: Double) {
        if screen == .home {
            #if os(iOS)
            clock += dt
            #endif
            return
        }
        guard screen == .flying else { return }
        clock += dt
        let oldScore = run.score, oldHearts = run.hearts
        run.step(dt)
        if run.score > best {
            best = run.score
            #if os(iOS)
            UserDefaults.standard.set(best,forKey:"highScore")
            #endif
        }
        #if os(iOS)
        if run.score != oldScore { UISelectionFeedbackGenerator().selectionChanged() }
        if run.hearts != oldHearts { UINotificationFeedbackGenerator().notificationOccurred(.warning) }
        #endif
        if run.hearts == 0 { screen = .lost }
        else if run.elapsed >= duration { screen = .arrived }
    }

    func paint(_ canvas: Ink, _ f: Field) {
        let start = screen == .home || screen == .guide
        let u = f.unit, mid = f.width/2
        let scene = canvas.at(mid,0,u)
        let shift = start ? 0 : run.y*32
        let horizon = f.horizon-shift
        let world = scene.at(0,horizon)
        let offset = start ? 0 : -run.x*96+sin(run.elapsed*0.6)*28
        world.sky(clock,offset,horizon)
        world.land(clock,start ? -1:run.progress,start ? 0.74:run.elapsed*2.35+0.74,offset,f.h-horizon,f.half)
        if start {
            let size = min(1.2,f.h/684)
            let float = sin(clock*2.1)*5
            let broom = scene.at(25,f.h*0.533+float,size,-0.08)
            for i in 0..<11 {
                let a = fract(Double(i)*0.618+clock*0.45)
                broom.glint(-82-89*a,-13+137*a+sin(Double(i)*1.5)*25,3+5*sin(a*3.14))
            }
            broom.rider(clock,0)
            scene.glint(125,f.h*0.51-float,10)
            scene.glint(137,f.h*0.51-float-14,4)
            scene.glint(86,f.h*0.626+float,7)
            for d in [-1.0,1.0] {
                scene.at(d*(f.half-107),f.h-4,d,0,1).verge(d<0 ? 1:2)
            }
            scene.at(-166,f.h*0.179,1,-0.069).title()
        } else {
            let center = f.h*0.504
            let playerX = run.x*f.reachX, playerY = center+run.y*f.reachY
            for i in route.indices.reversed() {
                let o = route[i], d = o.time-run.elapsed
                if d < -0.2 || d > 3.1 || run.collected.contains(i) {continue}
                let z = 1/(1+max(-0.19,d)*1.17)
                let px = o.x*f.reachX*z
                let py = horizon+(center+o.y*f.reachY-horizon)*z
                let g = scene.at(px,py,0.33+0.92*z,sin(clock*3+Double(i))*0.14)
                if o.danger { g.balloon() }
                else {
                    g.oval(0xffe266,0,0,21,21,0.38)
                    g.star()
                    g.glint(10,-10,5+sin(clock*6)*2)
                }
            }
            let hitAge = run.elapsed-run.lastHit
            if hitAge<0.25 { scene.box(0xff2424,-f.half,0,2*f.half,f.h,0.22*(1-hitAge*4)) }
            if hitAge>0.9 || Int(hitAge*10)%2 == 0 {
                scene.at(playerX,playerY,0.35,run.lean*0.33).rider(clock,run.lean)
            }
            let burst = (run.elapsed-run.lastStar)*2.6
            if burst < 1 {
                for i in 0..<10 {
                    let a = Double(i)*0.6283
                    let r = 18+burst*57
                    scene.glint(run.starX*f.reachX+r*cos(a),center+run.starY*f.reachY+r*sin(a),10*(1-burst))
                }
            }
        }
    }

    func begin() { run = Run(); previous = .zero; screen = .flying }

    func badge(_ score: Int, _ label: String) -> some View {
        HStack(spacing:8) {
            Canvas { c,_ in Ink(c).at(13,13,0.8).star() }.frame(width:26,height:26)
            Text(label+String(score)).font(.system(size:17,weight:.heavy,design:.rounded)).foregroundColor(.white)
        }
        .padding(.horizontal,13).frame(height:42).background(Capsule().fill(rgb(0x103852,0.87)))
    }
    func roundButton(_ mark: String, _ name: String, _ action: @escaping () -> Void) -> some View {
        Button(action:action) {
            ZStack {
                if mark == "Ⅱ" {
                    HStack(spacing:5) {
                        RoundedRectangle(cornerRadius:2).fill(Color.white).frame(width:6,height:19)
                        RoundedRectangle(cornerRadius:2).fill(Color.white).frame(width:6,height:19)
                    }
                } else { Text(mark).font(.system(size:23,weight:.heavy,design:.rounded)) }
            }
                .foregroundColor(.white).frame(width:44,height:44)
                .background(Circle().fill(rgb(0x103852,0.87)))
        }.buttonStyle(.plain).accessibilityLabel(name)
    }
    func primary(_ label: String, _ action: @escaping () -> Void) -> some View {
        Button(action:action) {
            HStack(spacing:12) {
                Canvas { c,_ in Ink(c).art(0x26364a,[2,3,999,2,0,5,0,7,1,21,10,999,24,12,24,14,21,16,7,25,999,4,27,2,26,2,23]) }
                    .frame(width:24,height:26)
                Text(label).font(.system(size:25,weight:.heavy,design:.rounded)).foregroundColor(rgb(0x26364a))
            }
            .frame(width:226,height:64)
            .background(Capsule().fill(LinearGradient(colors:[rgb(0xffe875),rgb(0xffb927)],startPoint:.top,endPoint:.bottom)))
            .overlay(Capsule().stroke(rgb(0xfff8d2),lineWidth:3))
            .background(Capsule().fill(rgb(0xb65d21)).offset(y:6))
            .background(Capsule().fill(rgb(0x173645)).frame(width:234,height:74).offset(y:4))
        }.buttonStyle(.plain)
    }

    func home(_ f: Field) -> some View {
        VStack {
            HStack {
                badge(best,"Best  ")
                Spacer()
                roundButton("?","How to play") { screen = .guide }
            }
            Spacer()
            primary("Take flight",begin)
                .padding(.bottom,max(28,f.height*0.082))
        }.padding(.horizontal,18).padding(.top,12)
    }

    var hud: some View {
        VStack(spacing:12) {
            HStack {
                badge(run.score,"")
                Spacer()
                HStack(spacing:2) {
                    ForEach(0..<3,id:\.self) { i in
                        Text("♥").font(.system(size:24,weight:.bold)).foregroundColor(rgb(i<run.hearts ? 0xff6259:0x6d8990))
                    }
                }.padding(.horizontal,12).frame(height:42).background(Capsule().fill(rgb(0x103852,0.87)))
                Spacer()
                roundButton("Ⅱ","Pause") { previous = .zero; screen = .paused }
            }
            GeometryReader { g in
                ZStack(alignment:.leading) {
                    Capsule().fill(rgb(0x183c55,0.55))
                    Capsule().fill(rgb(0xffdd59)).frame(width:max(6,g.size.width*min(1,run.progress)))
                }
            }.frame(height:6)
        }.padding(.horizontal,18).padding(.top,12)
    }

    var tip: some View {
        VStack {
            Spacer()
            if run.elapsed < 4.5 {
                Text("Drag to steer  •  Collect stars")
                    .font(.system(size:16,weight:.bold,design:.rounded)).foregroundColor(.white)
                    .padding(.horizontal,18).padding(.vertical,12).background(Capsule().fill(rgb(0x103852,0.87)))
            }
        }.padding(.bottom,30)
    }

    var panel: some View {
        ZStack {
            rgb(0x09223b,0.55)
            VStack(spacing:21) {
                Text(screen == .guide ? "How to fly":screen == .paused ? "Paused":screen == .lost ? "Rough landing":"Flight complete!")
                    .font(.system(size:29,weight:.heavy,design:.rounded)).foregroundColor(rgb(0x153a52))
                if screen == .guide {
                    Text("Drag anywhere to steer.\nFollow the golden stars and dodge red balloons.\n\nReach the forest with at least one heart left.")
                        .font(.system(size:17,weight:.medium,design:.rounded))
                        .foregroundColor(rgb(0x244c55)).multilineTextAlignment(.center).frame(width:245)
                } else {
                    badge(run.score,"Stars  ")
                    Text("Best  \(best)    •    \(Int(min(1,run.progress)*100))% flown")
                        .font(.system(size:17,weight:.bold,design:.rounded)).foregroundColor(rgb(0x244c55))
                }
                primary(screen == .paused ? "Resume":screen == .guide ? "Take flight":"Fly again") {
                    if screen == .paused { screen = .flying } else { begin() }
                }.padding(.vertical,7)
                HStack(spacing:32) {
                    if screen == .paused { Button("Restart",action:begin) }
                    Button("Home") { screen = .home }
                }.font(.system(size:18,weight:.bold,design:.rounded)).foregroundColor(rgb(0x19465c))
            }.padding(24).background(RoundedRectangle(cornerRadius:30).fill(rgb(0xfff8d9)))
        }
    }
}
