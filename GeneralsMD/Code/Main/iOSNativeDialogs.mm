/*
** GeneralsX @feature iOS 29/11/2026
** Native UIKit dialogs for Setup — Android AlertDialog parity.
*/
#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#import "iOSNativeDialogs.h"
#import <UIKit/UIKit.h>

namespace {

UIViewController *TopViewController()
{
	UIWindow *keyWindow = nil;
	if (@available(iOS 13.0, *)) {
		for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
			if (scene.activationState != UISceneActivationStateForegroundActive) {
				continue;
			}
			if (![scene isKindOfClass:[UIWindowScene class]]) {
				continue;
			}
			UIWindowScene *windowScene = (UIWindowScene *)scene;
			for (UIWindow *window in windowScene.windows) {
				if (window.isKeyWindow) {
					keyWindow = window;
					break;
				}
			}
			if (!keyWindow && windowScene.windows.count > 0) {
				keyWindow = windowScene.windows.firstObject;
			}
			if (keyWindow) {
				break;
			}
		}
	}
	if (!keyWindow) {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
		keyWindow = UIApplication.sharedApplication.keyWindow;
#pragma clang diagnostic pop
	}
	if (!keyWindow) {
		return nil;
	}
	UIViewController *vc = keyWindow.rootViewController;
	while (vc.presentedViewController) {
		vc = vc.presentedViewController;
	}
	return vc;
}

void PumpUntil(BOOL *done)
{
	// Allow the previous modal to finish dismissing before we block forever.
	[[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode
	                          beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
	while (done && !*done) {
		@autoreleasepool {
			[[NSRunLoop currentRunLoop] runMode:NSDefaultRunLoopMode
			                          beforeDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
		}
	}
}

NSString *NS(const char *utf8)
{
	if (!utf8) {
		return @"";
	}
	return [[NSString alloc] initWithUTF8String:utf8] ?: @"";
}

void PresentAlert(UIAlertController *alert)
{
	UIViewController *vc = TopViewController();
	if (!vc) {
		return;
	}
	if (alert.popoverPresentationController) {
		alert.popoverPresentationController.sourceView = vc.view;
		alert.popoverPresentationController.sourceRect =
			CGRectMake(CGRectGetMidX(vc.view.bounds), CGRectGetMidY(vc.view.bounds), 1, 1);
		alert.popoverPresentationController.permittedArrowDirections = 0;
	}
	[vc presentViewController:alert animated:YES completion:nil];
}

} // namespace

extern "C" int GX_iOS_PickList(const char *title, const char *message,
	const char *const *items, int count, int selectedIndex)
{
	if (!items || count <= 0) {
		return -1;
	}

	__block int result = -1;
	__block BOOL done = NO;

	void (^show)(void) = ^{
		UIAlertControllerStyle style = UIAlertControllerStyleActionSheet;
		if (UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad) {
			style = UIAlertControllerStyleAlert;
		}
		UIAlertController *alert =
			[UIAlertController alertControllerWithTitle:NS(title)
			                                    message:NS(message)
			                             preferredStyle:style];

		for (int i = 0; i < count; ++i) {
			NSString *label = NS(items[i]);
			if (i == selectedIndex) {
				label = [@"✓ " stringByAppendingString:label];
			}
			UIAlertAction *action =
				[UIAlertAction actionWithTitle:label
				                         style:UIAlertActionStyleDefault
				                       handler:^(UIAlertAction *_Nonnull) {
					                       result = i;
					                       done = YES;
				                       }];
			[alert addAction:action];
		}

		UIAlertAction *cancel =
			[UIAlertAction actionWithTitle:@"Cancel"
			                         style:UIAlertActionStyleCancel
			                       handler:^(UIAlertAction *_Nonnull) {
				                       result = -1;
				                       done = YES;
			                       }];
		[alert addAction:cancel];
		PresentAlert(alert);
	};

	if ([NSThread isMainThread]) {
		show();
		PumpUntil(&done);
	} else {
		dispatch_sync(dispatch_get_main_queue(), show);
		while (!done) {
			usleep(20000);
		}
	}
	return result;
}

extern "C" int GX_iOS_ActionButtons(const char *title, const char *message,
	const char *const *buttons, int buttonCount, const char *cancelLabel)
{
	if (!buttons || buttonCount <= 0) {
		return -1;
	}
	if (buttonCount > 8) {
		buttonCount = 8;
	}

	__block int result = -1;
	__block BOOL done = NO;

	void (^show)(void) = ^{
		UIAlertControllerStyle style = UIAlertControllerStyleActionSheet;
		if (UIDevice.currentDevice.userInterfaceIdiom == UIUserInterfaceIdiomPad) {
			style = UIAlertControllerStyleAlert;
		}
		UIAlertController *alert =
			[UIAlertController alertControllerWithTitle:NS(title)
			                                    message:NS(message)
			                             preferredStyle:style];

		for (int i = 0; i < buttonCount; ++i) {
			UIAlertActionStyle st = (i == 0) ? UIAlertActionStyleDefault : UIAlertActionStyleDefault;
			UIAlertAction *action =
				[UIAlertAction actionWithTitle:NS(buttons[i])
				                         style:st
				                       handler:^(UIAlertAction *_Nonnull) {
					                       result = i;
					                       done = YES;
				                       }];
			[alert addAction:action];
		}

		UIAlertAction *cancel =
			[UIAlertAction actionWithTitle:NS(cancelLabel && cancelLabel[0] ? cancelLabel : "Cancel")
			                         style:UIAlertActionStyleCancel
			                       handler:^(UIAlertAction *_Nonnull) {
				                       result = -1;
				                       done = YES;
			                       }];
		[alert addAction:cancel];
		PresentAlert(alert);
	};

	if ([NSThread isMainThread]) {
		show();
		PumpUntil(&done);
	} else {
		dispatch_sync(dispatch_get_main_queue(), show);
		while (!done) {
			usleep(20000);
		}
	}
	return result;
}

extern "C" void GX_iOS_Alert(const char *title, const char *message)
{
	__block BOOL done = NO;
	void (^show)(void) = ^{
		UIAlertController *alert =
			[UIAlertController alertControllerWithTitle:NS(title)
			                                    message:NS(message)
			                             preferredStyle:UIAlertControllerStyleAlert];
		[alert addAction:[UIAlertAction actionWithTitle:@"OK"
		                                          style:UIAlertActionStyleDefault
		                                        handler:^(UIAlertAction *_Nonnull) {
			                                        done = YES;
		                                        }]];
		PresentAlert(alert);
	};

	if ([NSThread isMainThread]) {
		show();
		PumpUntil(&done);
	} else {
		dispatch_sync(dispatch_get_main_queue(), show);
		while (!done) {
			usleep(20000);
		}
	}
}

#endif /* TARGET_OS_IPHONE */
