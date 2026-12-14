/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
#include <board/board_backend.h>
#include <board/board_ios.h>
#include <magic/magic_context.h>
#include "../showcase.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#import <UIKit/UIKit.h>

/* This single-window app keeps scene state across UIKit reconnects. The
 * controller owns only the current attachment and its native resources. */
@interface MDBSession : NSObject
@property(nonatomic, readonly) Showcase *state;
@property(nonatomic, copy) NSString *identifier;
@property(nonatomic) BOOL paused;
@end

@implementation MDBSession
- (instancetype)init {
    self = [super init];
    if (self) _state = showcase_create();
    return self;
}
- (void)dealloc { showcase_destroy(_state); }
@end

@interface MDBShowcaseAppDelegate : UIResponder <UIApplicationDelegate>
@property(nonatomic, strong) MDBSession *session;
@end

@interface MDBShowcaseViewController : UIViewController {
@private
    BoardBackend *_backend;
    Showcase *_showcase;
    UIView *_boardView;
    UILabel *_failureLabel;
    MDBSession *_session;
    BOOL _prefersLandscape;
    BOOL _geometryRequestDeferred;
    NSInteger _orientationOverride;
}
- (instancetype)initWithSession:(MDBSession *)session;
- (void)shutdownShowcase;
- (void)requestPreferredGeometry;
- (void)updatePreferredLandscape:(BOOL)landscape;
- (void)sceneDidBecomeActive;
@end

@interface MDBShowcaseSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property(nonatomic, strong) UIWindow *window;
@end

static uint64_t MDBLaunchTimeNs;

static NSString *MDBArgumentValue(NSArray<NSString *> *arguments, NSString *name) {
    NSUInteger index = [arguments indexOfObject:name];
    if (index == NSNotFound || index + 1 >= arguments.count) return nil;
    NSString *value = arguments[index + 1];
    return [value hasPrefix:@"-"] ? nil : value;
}

static BOOL MDBArgumentEnabled(NSArray<NSString *> *arguments, NSString *name) {
    NSString *value = MDBArgumentValue(arguments, name);
    if (!value) return [arguments containsObject:name];
    return [value isEqualToString:@"1"] || [value caseInsensitiveCompare:@"yes"] == NSOrderedSame ||
           [value caseInsensitiveCompare:@"true"] == NSOrderedSame;
}

typedef NS_ENUM(NSInteger, MDBOrientationOverride) {
    MDBOrientationOverrideNone = 0,
    MDBOrientationOverridePortrait,
    MDBOrientationOverrideLandscape,
    MDBOrientationOverrideFree
};

static MDBOrientationOverride MDBOrientationArgument(void) {
    NSString *orientation = MDBArgumentValue(NSProcessInfo.processInfo.arguments, @"-orientation");
    if (!orientation) return MDBOrientationOverrideNone;
    if ([orientation caseInsensitiveCompare:@"landscape"] == NSOrderedSame ||
        [orientation caseInsensitiveCompare:@"portrait"] == NSOrderedSame) {
        return [orientation caseInsensitiveCompare:@"landscape"] == NSOrderedSame
            ? MDBOrientationOverrideLandscape : MDBOrientationOverridePortrait;
    }
    if ([orientation caseInsensitiveCompare:@"free"] == NSOrderedSame)
        return MDBOrientationOverrideFree;
    return MDBOrientationOverrideNone;
}

static void MDBShowcaseOrientationChanged(void *user, int landscape) {
    if (!user) return;
    MDBShowcaseViewController *controller = (__bridge MDBShowcaseViewController *)user;
    dispatch_async(dispatch_get_main_queue(), ^{
        [controller updatePreferredLandscape:(landscape != 0)];
    });
}

static uint8_t *MDBReadBundledAsset(void *assets, const char *name, uint64_t *length) {
    if (!assets || !name || !length) return NULL;
    NSBundle *bundle = (__bridge NSBundle *)assets;
    NSURL *resourceURL = [bundle.resourceURL URLByAppendingPathComponent:[NSString stringWithUTF8String:name]];
    NSData *data = [NSData dataWithContentsOfURL:resourceURL options:NSDataReadingMappedIfSafe error:nil];
    if (!data) return NULL;
    uint8_t *bytes = (uint8_t *)malloc(data.length ? data.length : 1);
    if (!bytes) return NULL;
    if (data.length) memcpy(bytes, data.bytes, data.length);
    *length = (uint64_t)data.length;
    return bytes;
}

@implementation MDBShowcaseViewController

- (instancetype)initWithSession:(MDBSession *)session {
    self = [super initWithNibName:nil bundle:nil];
    if (self) {
        _session = session;
        NSString *scene = MDBArgumentValue(NSProcessInfo.processInfo.arguments, @"-scene");
        _orientationOverride = MDBOrientationArgument();
        _prefersLandscape = showcase_prefers_landscape(session.state, scene.UTF8String) != 0;
        if (_orientationOverride == MDBOrientationOverridePortrait) _prefersLandscape = NO;
        else if (_orientationOverride == MDBOrientationOverrideLandscape) _prefersLandscape = YES;
    }
    return self;
}

- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    if (_orientationOverride == MDBOrientationOverrideFree)
        return UIInterfaceOrientationMaskPortrait | UIInterfaceOrientationMaskLandscape;
    if (_orientationOverride == MDBOrientationOverridePortrait)
        return UIInterfaceOrientationMaskPortrait;
    if (_orientationOverride == MDBOrientationOverrideLandscape)
        return UIInterfaceOrientationMaskLandscape;
    return _prefersLandscape ? UIInterfaceOrientationMaskLandscape : UIInterfaceOrientationMaskPortrait;
}

- (BOOL)shouldAutorotate { return YES; }

- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation {
    if (_orientationOverride == MDBOrientationOverridePortrait) return UIInterfaceOrientationPortrait;
    if (_orientationOverride == MDBOrientationOverrideLandscape) return UIInterfaceOrientationLandscapeLeft;
    if (_orientationOverride == MDBOrientationOverrideFree) return UIInterfaceOrientationUnknown;
    return _prefersLandscape ? UIInterfaceOrientationLandscapeLeft : UIInterfaceOrientationPortrait;
}

- (UIStatusBarStyle)preferredStatusBarStyle { return UIStatusBarStyleLightContent; }

- (void)updatePreferredLandscape:(BOOL)landscape {
    if (!_showcase || _orientationOverride != MDBOrientationOverrideNone || _prefersLandscape == landscape) return;
    _prefersLandscape = landscape;
    if (@available(iOS 16.0, *)) [self setNeedsUpdateOfSupportedInterfaceOrientations];
    [self requestPreferredGeometry];
}

- (void)requestPreferredGeometry {
    if (_orientationOverride != MDBOrientationOverrideNone) return;
    if (@available(iOS 16.0, *)) {
        UIWindowScene *windowScene = self.viewIfLoaded.window.windowScene;
        if (!windowScene) return;
        UIInterfaceOrientationMask mask = _prefersLandscape
            ? (UIInterfaceOrientationMaskLandscapeLeft | UIInterfaceOrientationMaskLandscapeRight)
            : UIInterfaceOrientationMaskPortrait;
        UIWindowSceneGeometryPreferencesIOS *preferences =
            [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:mask];
        __weak MDBShowcaseViewController *weakSelf = self;
        [windowScene requestGeometryUpdateWithPreferences:preferences errorHandler:^(NSError *error) {
            MDBShowcaseViewController *strongSelf = weakSelf;
            if (!strongSelf) return;
            strongSelf->_geometryRequestDeferred = YES;
            NSLog(@"MDBShowcase: orientation geometry request deferred or rejected: %@", error.localizedDescription);
        }];
    } else {
        /* Older UIKit can reevaluate the dynamic mask after a physical rotation,
         * but has no public API for requesting a different scene geometry. */
        [UIViewController attemptRotationToDeviceOrientation];
    }
}

- (void)sceneDidBecomeActive {
    [self setPaused:NO];
    if (_geometryRequestDeferred) {
        _geometryRequestDeferred = NO;
        [self requestPreferredGeometry];
    }
}

- (void)showInitializationFailure:(NSString *)message {
    NSLog(@"MDBShowcase: %@", message);
    if (!_failureLabel) {
        _failureLabel = [[UILabel alloc] initWithFrame:CGRectZero];
        _failureLabel.translatesAutoresizingMaskIntoConstraints = NO;
        _failureLabel.numberOfLines = 0;
        _failureLabel.textAlignment = NSTextAlignmentCenter;
        _failureLabel.textColor = UIColor.secondaryLabelColor;
        [self.view addSubview:_failureLabel];
        [NSLayoutConstraint activateConstraints:@[
            [_failureLabel.leadingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.leadingAnchor constant:24],
            [_failureLabel.trailingAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.trailingAnchor constant:-24],
            [_failureLabel.centerYAnchor constraintEqualToAnchor:self.view.safeAreaLayoutGuide.centerYAnchor]]];
    }
    _failureLabel.text = message;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.blackColor;

    CGFloat scale = self.view.traitCollection.displayScale;
    if (scale <= 0) scale = 1.0;
    CGRect bounds = self.view.bounds;
    uint32_t width = (uint32_t)MAX(1, llround(bounds.size.width * scale));
    uint32_t height = (uint32_t)MAX(1, llround(bounds.size.height * scale));
    BoardBackendConfig config = {
        sizeof(BoardBackendConfig), BOARD_ABI_VERSION, BOARD_BACKEND_IOS,
        "MDB Showcase", width, height, (float)scale, 0, BOARD_HOST_MODE_FULLSCREEN_OWNED
    };
    BoardResult boardResult = board_backend_create(&config, &_backend);
    if (boardResult != BOARD_OK) {
        [self showInitializationFailure:@"Unable to create the native Board view."];
        return;
    }

    void *nativeView = NULL;
    if (board_ios_view_get(_backend, &nativeView) != BOARD_OK || !nativeView) {
        [self showInitializationFailure:@"Unable to obtain the native Board view."];
        return;
    }
    _boardView = (__bridge UIView *)nativeView;
    _boardView.translatesAutoresizingMaskIntoConstraints = NO;
    _boardView.backgroundColor = UIColor.blackColor;
    _boardView.opaque = YES;
    [self.view addSubview:_boardView];
    UILayoutGuide *safeArea = self.view.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [_boardView.leadingAnchor constraintEqualToAnchor:safeArea.leadingAnchor],
        [_boardView.trailingAnchor constraintEqualToAnchor:safeArea.trailingAnchor],
        [_boardView.topAnchor constraintEqualToAnchor:safeArea.topAnchor],
        [_boardView.bottomAnchor constraintEqualToAnchor:safeArea.bottomAnchor]]];

    NSString *documents = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    NSArray<NSString *> *arguments = NSProcessInfo.processInfo.arguments;
    NSString *scene = MDBArgumentValue(arguments, @"-scene");
    NSString *state = MDBArgumentValue(arguments, @"-state");
    ShowcaseOptions options = {
        scene.length ? scene.UTF8String : NULL,
        state.length ? state.UTF8String : NULL,
        documents.UTF8String,
        MDBArgumentEnabled(arguments, @"-benchmark"),
        MDBArgumentEnabled(arguments, @"-movie"),
        MDBLaunchTimeNs,
        (__bridge void *)NSBundle.mainBundle,
        MDBReadBundledAsset,
        (__bridge void *)self,
        MDBShowcaseOrientationChanged
    };
    _showcase = _session.state;

#if MDB_IOS_OPENGL
    MagicBackend magicBackend = MAGIC_BACKEND_OPENGL;
#elif MDB_IOS_METAL
    MagicBackend magicBackend = MAGIC_BACKEND_METAL;
#else
    MagicBackend magicBackend = MAGIC_BACKEND_CPU;
#endif
    if (!_showcase || !showcase_attach(_showcase, _backend, magicBackend, &options)) {
        [self showInitializationFailure:@"Unable to start the MDB Showcase scene. Check its bundled resources and launch arguments."];
        [self shutdownShowcase];
        return;
    }
}

- (void)setPaused:(BOOL)paused {
    if (!_showcase || _session.paused == paused) return;
    _session.paused = paused;
    showcase_pause(_showcase, paused ? 1 : 0);
}

- (void)sceneWillResignActive { [self setPaused:YES]; }

- (void)shutdownShowcase {
    if (_boardView) {
        [_boardView removeFromSuperview];
        _boardView = nil;
    }
    if (_showcase) {
        showcase_detach(_showcase);
        _showcase = NULL;
    }
    if (_backend) {
        board_backend_destroy(_backend);
        _backend = NULL;
    }
}

- (void)dealloc { [self shutdownShowcase]; }

@end

@implementation MDBShowcaseSceneDelegate

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)options {
    (void)options;
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.backgroundColor = UIColor.blackColor;
    MDBShowcaseAppDelegate *app = (MDBShowcaseAppDelegate *)UIApplication.sharedApplication.delegate;
    if (![app.session.identifier isEqualToString:session.persistentIdentifier]) {
        app.session = [MDBSession new];
        app.session.identifier = session.persistentIdentifier;
    }
    MDBShowcaseViewController *controller = [[MDBShowcaseViewController alloc] initWithSession:app.session];
    self.window.rootViewController = controller;
    [self.window makeKeyAndVisible];
    [controller loadViewIfNeeded];
    [controller requestPreferredGeometry];
}

- (void)sceneDidDisconnect:(UIScene *)scene {
    (void)scene;
    [(MDBShowcaseViewController *)self.window.rootViewController shutdownShowcase];
    self.window = nil;
}

- (void)sceneWillResignActive:(UIScene *)scene {
    (void)scene;
    [(MDBShowcaseViewController *)self.window.rootViewController sceneWillResignActive];
}

- (void)sceneDidBecomeActive:(UIScene *)scene {
    (void)scene;
    [(MDBShowcaseViewController *)self.window.rootViewController sceneDidBecomeActive];
}

- (void)sceneDidEnterBackground:(UIScene *)scene {
    (void)scene;
    [(MDBShowcaseViewController *)self.window.rootViewController sceneWillResignActive];
}

@end

@implementation MDBShowcaseAppDelegate
- (void)application:(UIApplication *)application didDiscardSceneSessions:(NSSet<UISceneSession *> *)sessions {
    (void)application;
    for (UISceneSession *session in sessions)
        if ([_session.identifier isEqualToString:session.persistentIdentifier]) self.session = nil;
}

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)options {
    (void)application;
    (void)options;
    return YES;
}
@end

int main(int argc, char *argv[]) {
    @autoreleasepool {
        MDBLaunchTimeNs = showcase_now();
        return UIApplicationMain(argc, argv, nil, NSStringFromClass(MDBShowcaseAppDelegate.class));
    }
}
