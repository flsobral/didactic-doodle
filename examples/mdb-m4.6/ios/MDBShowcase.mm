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

@interface MDBShowcaseViewController : UIViewController {
@private
    BoardBackend *_backend;
    Showcase *_showcase;
    UIView *_boardView;
    UILabel *_failureLabel;
    BOOL _paused;
}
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

static NSString *MDBOrientationArgument(void) {
    NSString *orientation = MDBArgumentValue(NSProcessInfo.processInfo.arguments, @"-orientation");
    if ([orientation caseInsensitiveCompare:@"landscape"] == NSOrderedSame ||
        [orientation caseInsensitiveCompare:@"portrait"] == NSOrderedSame) return orientation.lowercaseString;
    return nil;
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

- (UIInterfaceOrientationMask)supportedInterfaceOrientations {
    NSString *orientation = MDBOrientationArgument();
    if ([orientation isEqualToString:@"landscape"])
        return UIInterfaceOrientationMaskLandscape;
    if ([orientation isEqualToString:@"portrait"])
        return UIInterfaceOrientationMaskPortrait;
    return UIInterfaceOrientationMaskPortrait | UIInterfaceOrientationMaskLandscape;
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
    self.view.backgroundColor = UIColor.systemBackgroundColor;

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
        MDBReadBundledAsset
    };
    _showcase = showcase_create();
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
    if (_paused == paused) return;
    _paused = paused;
    if (_showcase) showcase_pause(_showcase, paused ? 1 : 0);
}

- (void)sceneWillResignActive { [self setPaused:YES]; }
- (void)sceneDidBecomeActive { [self setPaused:NO]; }

- (void)shutdownShowcase {
    if (_boardView) {
        [_boardView removeFromSuperview];
        _boardView = nil;
    }
    if (_showcase) {
        showcase_detach(_showcase);
        showcase_destroy(_showcase);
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
    (void)session;
    (void)options;
    if (![scene isKindOfClass:UIWindowScene.class]) return;
    self.window = [[UIWindow alloc] initWithWindowScene:(UIWindowScene *)scene];
    self.window.rootViewController = [MDBShowcaseViewController new];
    [self.window makeKeyAndVisible];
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

@interface MDBShowcaseAppDelegate : UIResponder <UIApplicationDelegate>
@end

@implementation MDBShowcaseAppDelegate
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
