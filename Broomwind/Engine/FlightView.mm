#define GLES_SILENCE_DEPRECATION
#import <OpenGLES/ES3/gl.h>
#import "FlightView.h"
#import <GLKit/GLKit.h>
#import "Renderer.hpp"
#include <memory>

@interface BWFlightView () <GLKViewDelegate>
@end

@implementation BWFlightView {
    GLKView *_surface;
    CADisplayLink *_clock;
    std::unique_ptr<wind::Renderer> _renderer;
    UIButton *_pause, *_restart;
    UILabel *_hint, *_points, *_result;
    UISelectionFeedbackGenerator *_feedback;
    float _steer, _lift;
    double _last;
    BOOL _paused;
}

- (UIButton *)button:(NSString *)name action:(SEL)action label:(NSString *)label {
    UIButton *button = [UIButton buttonWithType:UIButtonTypeSystem];
    [button setImage:[UIImage systemImageNamed:name] forState:UIControlStateNormal];
    button.accessibilityLabel = label;
    button.tintColor = UIColor.whiteColor;
    button.backgroundColor = [UIColor colorWithWhite:0 alpha:0.28];
    button.layer.cornerRadius = 22;
    [button addTarget:self action:action forControlEvents:UIControlEventTouchUpInside];
    [self.view addSubview:button];
    return button;
}
- (UILabel *)label:(CGFloat)size {
    UILabel *label = [UILabel new];
    label.font = [UIFont systemFontOfSize:size weight:UIFontWeightSemibold];
    label.textAlignment = NSTextAlignmentCenter;
    label.textColor = UIColor.whiteColor;
    label.layer.shadowColor = UIColor.blackColor.CGColor;
    label.layer.shadowOpacity = .94;
    label.layer.shadowRadius = 4;
    label.layer.shadowOffset = CGSizeMake(0,1);
    label.numberOfLines = 0;
    [self.view addSubview:label];
    return label;
}
- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.blackColor;
    _hint = [self label:16];
    EAGLContext *context = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    if (!context || ![EAGLContext setCurrentContext:context]) {
        _hint.text = @"This device could not start the 3D renderer.";
        return;
    }
    _surface = [[GLKView alloc] initWithFrame:self.view.bounds context:context];
    _surface.drawableDepthFormat = GLKViewDrawableDepthFormat24;
    _surface.drawableMultisample = GLKViewDrawableMultisample4X;
    _surface.enableSetNeedsDisplay = NO;
    _surface.delegate = self;
    [self.view insertSubview:_surface atIndex:0];
    try {
        _renderer = std::make_unique<wind::Renderer>();
        NSArray<NSString *> *files = @[@"Sky",@"Materials",@"Trees",@"Grass"];
        for (int i=0; i<4; ++i) {
            NSString *path = [NSBundle.mainBundle pathForResource:files[i] ofType:@"png" inDirectory:@"Scenery"];
            UIImage *image = path ? [UIImage imageWithContentsOfFile:path] : nil;
            if (!image.CGImage) throw std::runtime_error("Missing scenery file");
            size_t w=CGImageGetWidth(image.CGImage), h=CGImageGetHeight(image.CGImage);
            std::vector<unsigned char> pixels(w*h*4);
            CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
            CGContextRef bitmap=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,space,
                kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big);
            CGColorSpaceRelease(space);
            if (!bitmap) throw std::runtime_error("Texture decoding failed");
            CGContextDrawImage(bitmap,CGRectMake(0,0,w,h),image.CGImage);
            CGContextRelease(bitmap);
            // Convert Core Graphics premultiplied pixels to straight alpha for the foliage shader.
            for(size_t k=0;k<pixels.size();k+=4) {
                int a=pixels[k+3];
                if(a>0 && a<255) for(int j=0;j<3;j++)
                    pixels[k+j]=std::min(255,(pixels[k+j]*255+a/2)/a);
            }
            _renderer->image(i,(int)w,(int)h,pixels.data());
        }
    } catch (const std::exception& error) {
        NSLog(@"Flight error: %s",error.what());
        _renderer.reset();
        _hint.text = @"Unable to load the flight scenery.";
        return;
    }
    _feedback = [UISelectionFeedbackGenerator new];
    _points = [self label:16];
    _result = [self label:27];
    _hint.text = @"Tap to fly   ·   Drag to catch golden leaves";
    _pause = [self button:@"pause.fill" action:@selector(togglePause) label:@"Pause"];
    _restart = [self button:@"arrow.counterclockwise" action:@selector(restart) label:@"Restart"];
    _pause.hidden = _restart.hidden = YES;
    [_surface addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(launch)]];
    UIPanGestureRecognizer *pan = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(steer:)];
    pan.maximumNumberOfTouches=1;
    [_surface addGestureRecognizer:pan];
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(inactive:)
        name:UIApplicationWillResignActiveNotification object:nil];
}
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect bounds = self.view.bounds;
    _surface.frame = bounds;
    _surface.contentScaleFactor = MIN(UIScreen.mainScreen.scale, 1680.0/MAX(1.0,CGRectGetWidth(bounds)));
    CGRect safe = UIEdgeInsetsInsetRect(bounds,self.view.safeAreaInsets);
    CGFloat mid = CGRectGetMidX(safe), bottom = CGRectGetMaxY(safe);
    _pause.frame = CGRectMake(CGRectGetMaxX(safe)-54,CGRectGetMinY(safe)+8,44,44);
    _restart.frame = CGRectMake(mid-22,CGRectGetMidY(safe)+53,44,44);
    _hint.frame = CGRectMake(safe.origin.x,bottom-50,safe.size.width,42);
    _result.frame = CGRectMake(safe.origin.x,CGRectGetMidY(safe)-59,safe.size.width,105);
    _points.frame = CGRectMake(CGRectGetMaxX(safe)-114,bottom-39,105,34);
    _points.textAlignment = NSTextAlignmentRight;
}
- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    if (!_renderer || _clock) return;
    _last=0;
    _clock=[CADisplayLink displayLinkWithTarget:self selector:@selector(step:)];
    _clock.preferredFramesPerSecond=60;
    [_clock addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}
- (void)viewDidDisappear:(BOOL)animated {
    [super viewDidDisappear:animated];
    [_clock invalidate]; _clock=nil;
    [self inactive:nil];
}
- (void)dealloc {
    [NSNotificationCenter.defaultCenter removeObserver:self];
    if (_surface) [EAGLContext setCurrentContext:_surface.context];
    _renderer.reset();
    [EAGLContext setCurrentContext:nil];
}
- (void)inactive:(NSNotification *)note {
    if (_renderer && _renderer->game.started && !_paused && !_renderer->game.finished) [self togglePause];
    _last=0;
}
- (void)launch {
    if (_paused || _renderer->game.finished) return;
    _renderer->game.started=true;
    _pause.hidden=NO; _hint.hidden=YES;
}
- (void)steer:(UIPanGestureRecognizer *)pan {
    if (_paused || _renderer->game.finished) return;
    if (pan.state == UIGestureRecognizerStateBegan) [self launch];
    if (pan.state==UIGestureRecognizerStateChanged || pan.state==UIGestureRecognizerStateBegan) {
        CGPoint drag=[pan translationInView:_surface];
        CGFloat reach=MAX(57,_surface.bounds.size.height*.24);
        _steer=std::clamp(float(drag.x/reach),-1.f,1.f);
        _lift=std::clamp(float(-drag.y/reach),-1.f,1.f);
    } else { _steer=0; _lift=0; }
}
- (void)togglePause {
    _paused=!_paused;
    _last=0; _steer=_lift=0;
    _restart.hidden=!_paused;
    _result.text=_paused ? @"Paused" : @"";
    [_pause setImage:[UIImage systemImageNamed:_paused ? @"play.fill" : @"pause.fill"] forState:UIControlStateNormal];
    _pause.accessibilityLabel=_paused ? @"Resume" : @"Pause";
}
- (void)restart {
    if (_paused) [self togglePause];
    _renderer->game=wind::Flight();
    _renderer->game.camera(0);
    _restart.hidden=YES;
    _points.text=_result.text=@"";
    _last=0; _steer=_lift=0;
    [self launch];
}
- (void)step:(CADisplayLink *)link {
    if (UIApplication.sharedApplication.applicationState!=UIApplicationStateActive) return;
    wind::Flight& game=_renderer->game;
    if (_paused || game.finished) return;
    double dt=_last>0 ? MIN(.10,link.timestamp-_last) : 0;
    _last=link.timestamp;
    int previousLeaves=game.leaves;
    while (dt>0) {
        double tick=MIN(dt,1.0/90);
        game.advance((float)tick,_steer,_lift);
        dt-=tick;
    }
    if (game.leaves!=previousLeaves) [_feedback selectionChanged];
    if (game.started) _points.text=[NSString stringWithFormat:@"%d",(int)game.points];
    if (game.finished) {
        NSUserDefaults *prefs=NSUserDefaults.standardUserDefaults;
        NSInteger best=MAX([prefs integerForKey:@"valleyBest"],(NSInteger)game.points);
        [prefs setInteger:best forKey:@"valleyBest"];
        _points.text=@"";
        _result.text=[NSString stringWithFormat:@"Flight complete   ·   %d/15 leaves\n%d points   ·   Best %ld",game.leaves,(int)game.points,(long)best];
        _pause.hidden=YES; _restart.hidden=NO;
    }
    [_surface display];
}
- (void)glkView:(GLKView *)view drawInRect:(CGRect)rect {
    if (_renderer) _renderer->draw((int)view.drawableWidth,(int)view.drawableHeight);
}
@end
