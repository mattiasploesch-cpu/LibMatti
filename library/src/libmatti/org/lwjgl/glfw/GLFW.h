




#ifndef MATTICRAFT_LWJGL_GLFW_GLFW_H
#define MATTICRAFT_LWJGL_GLFW_GLFW_H

#include <stddef.h>

// Java: public static final int ... (values from org.lwjgl.glfw.GLFW)
#define LIBMATTI_GLFW_FALSE 0
#define LIBMATTI_GLFW_TRUE 1
#define LIBMATTI_GLFW_NO_ERROR 0
#define LIBMATTI_GLFW_CLIENT_API 0x00022001
#define LIBMATTI_GLFW_NO_API 0
#define LIBMATTI_GLFW_CONTEXT_CREATION_API 0x00022004
#define LIBMATTI_GLFW_CONTEXT_VERSION_MAJOR 0x00022002
#define LIBMATTI_GLFW_CONTEXT_VERSION_MINOR 0x00022003
#define LIBMATTI_GLFW_OPENGL_API 0x00030001
#define LIBMATTI_GLFW_NATIVE_CONTEXT_API 0x00036001
#define LIBMATTI_GLFW_OPENGL_PROFILE 0x00022008
#define LIBMATTI_GLFW_OPENGL_CORE_PROFILE 0x00032001
#define LIBMATTI_GLFW_OPENGL_FORWARD_COMPAT 0x00022006
#define LIBMATTI_GLFW_OPENGL_DEBUG_CONTEXT 0x00022007
#define LIBMATTI_GLFW_SOFT_FULLSCREEN 0x00020010
#define LIBMATTI_GLFW_VISIBLE 0x00020004
#define LIBMATTI_GLFW_FOCUSED 0x0002000D
#define LIBMATTI_GLFW_RESIZABLE 0x00020003
#define LIBMATTI_GLFW_DECORATED 0x00020001
#define LIBMATTI_GLFW_PLATFORM 0x00050003
#define LIBMATTI_GLFW_PLATFORM_COCOA 0x00060002
#define LIBMATTI_GLFW_PLATFORM_WAYLAND 0x00060003
#define LIBMATTI_GLFW_PLATFORM_X11 0x00060004
#define LIBMATTI_GLFW_X11_CLASS_NAME 0x00024001
#define LIBMATTI_GLFW_X11_INSTANCE_NAME 0x00024002
#define LIBMATTI_GLFW_CURSOR 0x00033001
#define LIBMATTI_GLFW_CURSOR_NORMAL 0x00034001
#define LIBMATTI_GLFW_CURSOR_HIDDEN 0x00034002
#define LIBMATTI_GLFW_CURSOR_DISABLED 0x00034003
#define LIBMATTI_GLFW_KEY_SPACE 32
#define LIBMATTI_GLFW_KEY_A 65
#define LIBMATTI_GLFW_KEY_B 66
#define LIBMATTI_GLFW_KEY_C 67
#define LIBMATTI_GLFW_KEY_D 68
#define LIBMATTI_GLFW_KEY_E 69
#define LIBMATTI_GLFW_KEY_F 70
#define LIBMATTI_GLFW_KEY_G 71
#define LIBMATTI_GLFW_KEY_H 72
#define LIBMATTI_GLFW_KEY_I 73
#define LIBMATTI_GLFW_KEY_J 74
#define LIBMATTI_GLFW_KEY_K 75
#define LIBMATTI_GLFW_KEY_L 76
#define LIBMATTI_GLFW_KEY_M 77
#define LIBMATTI_GLFW_KEY_N 78
#define LIBMATTI_GLFW_KEY_O 79
#define LIBMATTI_GLFW_KEY_P 80
#define LIBMATTI_GLFW_KEY_Q 81
#define LIBMATTI_GLFW_KEY_R 82
#define LIBMATTI_GLFW_KEY_S 83
#define LIBMATTI_GLFW_KEY_T 84
#define LIBMATTI_GLFW_KEY_U 85
#define LIBMATTI_GLFW_KEY_V 86
#define LIBMATTI_GLFW_KEY_W 87
#define LIBMATTI_GLFW_KEY_X 88
#define LIBMATTI_GLFW_KEY_Y 89
#define LIBMATTI_GLFW_KEY_Z 90
#define LIBMATTI_GLFW_KEY_ESCAPE 256
// text-entry keys the chat screen polls
#define LIBMATTI_GLFW_KEY_ENTER 257
#define LIBMATTI_GLFW_KEY_BACKSPACE 259
#define LIBMATTI_GLFW_KEY_DELETE 261
#define LIBMATTI_GLFW_KEY_UP 265
#define LIBMATTI_GLFW_KEY_DOWN 264
#define LIBMATTI_GLFW_KEY_PAGE_UP 266
#define LIBMATTI_GLFW_KEY_PAGE_DOWN 267
#define LIBMATTI_GLFW_KEY_KP_ENTER 335
#define LIBMATTI_GLFW_KEY_SLASH 47
// the GLFW key codes the vanilla KeyMappings bind (Java: the Options defaults)
#define LIBMATTI_GLFW_KEY_LEFT_SHIFT 340
#define LIBMATTI_GLFW_KEY_LEFT_CONTROL 341
#define LIBMATTI_GLFW_KEY_F1 290
#define LIBMATTI_GLFW_KEY_F2 291
#define LIBMATTI_GLFW_KEY_F3 292
#define LIBMATTI_GLFW_KEY_F4 293
#define LIBMATTI_GLFW_KEY_1 49
#define LIBMATTI_GLFW_KEY_2 50
#define LIBMATTI_GLFW_KEY_3 51
#define LIBMATTI_GLFW_KEY_4 52
#define LIBMATTI_GLFW_KEY_5 53
#define LIBMATTI_GLFW_KEY_6 54
#define LIBMATTI_GLFW_KEY_7 55
#define LIBMATTI_GLFW_KEY_8 56
#define LIBMATTI_GLFW_KEY_9 57
// the GLFW mouse-button codes (Java: InputConstants.Type.MOUSE)
#define LIBMATTI_GLFW_MOUSE_BUTTON_1 0
#define LIBMATTI_GLFW_MOUSE_BUTTON_2 1
#define LIBMATTI_GLFW_MOUSE_BUTTON_3 2
#define LIBMATTI_GLFW_PRESS 1
#define LIBMATTI_GLFW_RELEASE 0

// Java: public static boolean glfwInit()
int LIBMATTI_GLFW_glfwInit(void);
// Java: public static void glfwInitHint(int hint, int value)
void LIBMATTI_GLFW_glfwInitHint(int hint, int value);
// Java: public static int glfwGetPlatform()
int LIBMATTI_GLFW_glfwGetPlatform(void);
// Java: public static boolean glfwPlatformSupported(int platform)
int LIBMATTI_GLFW_glfwPlatformSupported(int platform);
// Java: public static void glfwDefaultWindowHints()
void LIBMATTI_GLFW_glfwDefaultWindowHints(void);
// Java: public static void glfwWindowHint(int hint, int value)
void LIBMATTI_GLFW_glfwWindowHint(int hint, int value);
// Java: public static void glfwWindowHintString(int hint, String value)
void LIBMATTI_GLFW_glfwWindowHintString(int hint, const char *value);
// Java: public static long glfwCreateWindow(int width, int height, String title, long monitor, long share)
long LIBMATTI_GLFW_glfwCreateWindow(int width, int height, const char *title, long monitor, long share);
// Java: public static void glfwDestroyWindow(long window)
void LIBMATTI_GLFW_glfwDestroyWindow(long window);
// Java: public static long glfwGetPrimaryMonitor()
long LIBMATTI_GLFW_glfwGetPrimaryMonitor(void);
// Java: public static GLFWVidMode glfwGetVideoMode(long monitor) - fills w/h, 0 = null
int LIBMATTI_GLFW_glfwGetVideoMode(long monitor, int *width, int *height, int *redBits, int *greenBits, int *blueBits, int *refreshRate);
// Java: public static void glfwGetMonitorPos(long monitor, int[] xpos, int[] ypos)
void LIBMATTI_GLFW_glfwGetMonitorPos(long monitor, int *xpos, int *ypos);
// Java: public static void glfwGetWindowSize(long window, int[] width, int[] height)
void LIBMATTI_GLFW_glfwGetWindowSize(long window, int *width, int *height);
// Java: public static void glfwSetWindowSizeCallback(long window, GLFWWindowSizeCallbackI cb) - NULL cb unsets
typedef void (*LIBMATTI_GLFW_WindowSizeCallback)(long window, int width, int height);
void LIBMATTI_GLFW_glfwSetWindowSizeCallback(long window, LIBMATTI_GLFW_WindowSizeCallback callback);
// Java: public static void glfwMaximizeWindow(long window)
void LIBMATTI_GLFW_glfwMaximizeWindow(long window);
// Java: public static void glfwSetWindowPos(long window, int xpos, int ypos)
void LIBMATTI_GLFW_glfwSetWindowPos(long window, int xpos, int ypos);
// Java: public static void glfwSetWindowMonitor(long window, long monitor, int xpos, int ypos, int width, int height, int refreshRate) - monitor 0 returns to windowed mode
void LIBMATTI_GLFW_glfwSetWindowMonitor(long window, long monitor, int xpos, int ypos, int width, int height, int refreshRate);
// Java: public static void glfwGetWindowPos(long window, int[] xpos, int[] ypos)
void LIBMATTI_GLFW_glfwGetWindowPos(long window, int *xpos, int *ypos);
// Java: public static void glfwSetWindowTitle(long window, String title)
void LIBMATTI_GLFW_glfwSetWindowTitle(long window, const char *title);
// Java: public static void glfwShowWindow(long window)
void LIBMATTI_GLFW_glfwShowWindow(long window);
// Java: public static void glfwPollEvents()
void LIBMATTI_GLFW_glfwPollEvents(void);

// Mouse wheel: GLFW reports scrolling through a callback, so the port buffers
// the wheel deltas and hands them out once per frame (menu + hotbar).
double LIBMATTI_GLFW_glfwConsumeScroll(void);
// Java: public static void glfwMakeContextCurrent(long window)
void LIBMATTI_GLFW_glfwMakeContextCurrent(long window);

long LIBMATTI_GLFW_glfwGetCurrentContext(void);
// Java: public static void glfwSwapInterval(int interval)
void LIBMATTI_GLFW_glfwSwapInterval(int interval);
// Java: public static void glfwWaitEventsTimeout(double timeout)
void LIBMATTI_GLFW_glfwWaitEventsTimeout(double timeout);
// Java: public static void glfwPostEmptyEvent(void)
void LIBMATTI_GLFW_glfwPostEmptyEvent(void);
// Java: public static void glfwSwapBuffers(long window)
void LIBMATTI_GLFW_glfwSwapBuffers(long window);
// Java: public static int glfwGetError(String[] description) - description may be NULL
int LIBMATTI_GLFW_glfwGetError(const char **description);
// Java: public static int glfwWindowShouldClose(long window)
int LIBMATTI_GLFW_glfwWindowShouldClose(long window);
// Java: public static int glfwGetKey(long window, int key)
int LIBMATTI_GLFW_glfwGetKey(long window, int key);
// Java: public static int glfwGetWindowAttrib(long window, int attrib)
int LIBMATTI_GLFW_glfwGetWindowAttrib(long window, int attrib);
// Java: public static int glfwGetMouseButton(long window, int button)
int LIBMATTI_GLFW_glfwGetMouseButton(long window, int button);
// Java: public static void glfwSetInputMode(long window, int mode, int value)
void LIBMATTI_GLFW_glfwSetInputMode(long window, int mode, int value);
// Java: public static void glfwGetCursorPos(long window, double[] xpos, double[] ypos)
void LIBMATTI_GLFW_glfwGetCursorPos(long window, double *xpos, double *ypos);
// Java: public static String glfwGetClipboardString(long window) - NULL when
// the clipboard is empty or GLFW is unavailable.
const char *LIBMATTI_GLFW_glfwGetClipboardString(long window);
// Java: public static void glfwSetClipboardString(long window, String string)
void LIBMATTI_GLFW_glfwSetClipboardString(long window, const char *string);

void LIBMATTI_GLFW_glfwTerminate(void);

void LIBMATTI_GLFW_glfwSetWindowShouldClose(long window, int value);

void LIBMATTI_GLFW_glfwGetFramebufferSize(long window, int *width, int *height);

void LIBMATTI_GLFW_glfwFocusWindow(long window);

double LIBMATTI_GLFW_glfwGetTime(void);

// Java: public static boolean glfwVulkanSupported()
int LIBMATTI_GLFW_glfwVulkanSupported(void);
// Java: public static PointerBuffer glfwGetRequiredInstanceExtensions()
// Returns the instance extension names GLFW needs for surface creation; *count
// receives the number of entries (NULL and 0 when Vulkan is unsupported).
const char **LIBMATTI_GLFW_glfwGetRequiredInstanceExtensions(unsigned int *count);
// Java: public static int glfwCreateWindowSurface(VkInstance, long window,
// VkAllocationCallbacks, VkSurfaceKHR) - the port keeps the Vulkan handles as
// void* so the GLFW binding does not depend on the Vulkan headers.
int LIBMATTI_GLFW_glfwCreateWindowSurface(void *instance, long window, const void *allocator,
                                          void **surface);

#endif
