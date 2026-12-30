import Foundation

enum Screen { case home, guide, flying, paused, lost, arrived }
let duration = 48.0
struct Target {
    let time: Double
    let x: Double
    let y: Double
    let danger: Bool
}

let route: [Target] = {
    var targets: [Target] = []
    // Each group crosses the flight plane in a short arc.
    for n in 0..<15 {
        let x = [0.0,-0.59,0.36,0.64,-0.34,0.02,0.67,-0.4,0.4,-0.63,0.1,0.63,-0.56,0.57,0.0][n]
        let y = [0.40,0.05,-0.54,0.34,0.52,-0.34,0.0,-0.61,0.37,0.25,-0.65,0.16,0.54,-0.48,0.0][n]
        let t = 2.6+Double(n)*3.0
        for j in 0..<3 {
            let arc = n == 0 ? 0:Double(j-1)*0.16
            targets.append(Target(time:t+0.44*Double(j),x:x+arc,y:y-arc,danger:false))
        }
        if n > 0 {
            targets.append(Target(time:t+0.3,x:x>0 ? x-0.86:x+0.86,y:y,danger:true))
        }
        if n == 2 || n == 6 || n == 9 || n == 13 {
            targets.append(Target(time:t+0.7,x:0,y:0.4,danger:true))
        }
        if n >= 4 {
            targets.append(Target(time:t+1.7,x:x,y:y,danger:true))
        }
    }
    return targets.sorted { $0.time < $1.time }
}()

struct Run {
    var elapsed = 0.0
    var score = 0
    var hearts = 3
    var x = 0.0, y = 0.4, goalX = 0.0, goalY = 0.4
    var lean = 0.0
    var collected = Set<Int>()
    var lastHit = -5.0, lastStar = -5.0
    var starX = 0.0, starY = 0.0
    var progress: Double { elapsed / duration }
    mutating func step(_ dt: Double) {
        elapsed += dt
        let ease = min(1,dt*13)
        lean += (clamp((goalX-x)*3,-1,1)-lean)*min(dt*8,1)
        x += (goalX-x)*ease
        y += (goalY-y)*ease
        for (i,item) in route.enumerated() {
            let diff = item.time-elapsed
            if diff > 0.12 { break }
            if diff < -0.14 || collected.contains(i) { continue }
            let dx = x-item.x, dy = y-item.y
            let radius = item.danger ? 0.245:0.33
            guard dx*dx+dy*dy < radius*radius else {continue}
            collected.insert(i)
            if item.danger {
                if elapsed-lastHit>1 {
                    hearts -= 1
                    lastHit = elapsed
                }
            } else {
                score += 1
                starX = item.x
                starY = item.y
                lastStar = elapsed
            }
        }
    }
}
