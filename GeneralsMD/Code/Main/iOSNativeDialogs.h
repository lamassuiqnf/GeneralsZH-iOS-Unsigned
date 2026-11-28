/*
** GeneralsX @feature iOS 29/11/2026
** UIKit dialogs for the Setup launcher — replaces nested SDL_ShowMessageBox
** (which crashes on iOS when chained, especially for language pickers).
** Matches Android AlertDialog single-choice / action flows.
*/
#pragma once

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Single-choice list (Android AlertDialog.setSingleChoiceItems).
 * @param title UTF-8 title
 * @param message UTF-8 optional subtitle (may be NULL)
 * @param items UTF-8 labels (Unicode OK — UIKit handles it)
 * @param count number of items
 * @param selectedIndex currently selected (checkmark), or -1
 * @return selected index, or -1 if cancelled
 */
int GX_iOS_PickList(const char *title, const char *message,
	const char *const *items, int count, int selectedIndex);

/**
 * Action sheet / alert with up to 8 buttons (Cancel is separate).
 * @return button index 0..buttonCount-1, or -1 if Cancel / dismiss
 */
int GX_iOS_ActionButtons(const char *title, const char *message,
	const char *const *buttons, int buttonCount, const char *cancelLabel);

/** Simple OK alert (blocks until dismissed). */
void GX_iOS_Alert(const char *title, const char *message);

#ifdef __cplusplus
}
#endif

#endif /* TARGET_OS_IPHONE */
