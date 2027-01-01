// Left Alt with Space belongs to the game. Windows gives both to the menu of the window, where a jump out of a slide ended.
#include "AbWindow.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "GenericPlatform/GenericWindow.h"
#include "Widgets/SWindow.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Windows/AllowWindowsPlatformTypes.h"

static HWND Held = nullptr;
static WNDPROC Before = nullptr;

/** Everything goes on to the engine, the keys themselves too. Only what would open the menu of the window by key ends here. Alt with F4 and with Enter are untouched. */
static LRESULT CALLBACK KeepKeys(HWND Window, UINT Message, WPARAM W, LPARAM L)
{
	if (Message == WM_SYSCHAR && W == VK_SPACE) { return 0; }
	if (Message == WM_SYSCOMMAND && (W & 0xFFF0) == SC_KEYMENU) { return 0; }
	return ::CallWindowProcW(Before, Window, Message, W, L);
}
#endif

void AbWindow::Keep()
{
#if PLATFORM_WINDOWS
	if (Held || GIsEditor || !GEngine || !GEngine->GameViewport) { return; }
	const TSharedPtr<SWindow> Window = GEngine->GameViewport->GetWindow();
	const TSharedPtr<FGenericWindow> Native = Window.IsValid() ? Window->GetNativeWindow() : nullptr;
	const HWND Own = Native.IsValid() ? static_cast<HWND>(Native->GetOSWindowHandle()) : nullptr;
	if (!Own || !::IsWindow(Own)) { return; }
	Before = reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(Own, GWLP_WNDPROC));
	if (Before) { Held = Own; ::SetWindowLongPtrW(Own, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&KeepKeys)); }
#endif
}
void AbWindow::Release()
{
#if PLATFORM_WINDOWS
	// Only while nobody else has come after us.
	if (Held && ::IsWindow(Held) && reinterpret_cast<WNDPROC>(::GetWindowLongPtrW(Held, GWLP_WNDPROC)) == &KeepKeys) { ::SetWindowLongPtrW(Held, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Before)); Held = nullptr; }
#endif
}

#if PLATFORM_WINDOWS
#include "Windows/HideWindowsPlatformTypes.h"
#endif
