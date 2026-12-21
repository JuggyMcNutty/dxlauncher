/* xsdk's kernel.h as src/platform/xbox360/fs.c uses it, for its host test
 * (test_xbox360_fs.c): the running image's name as the loader gives it,
 * which the test sets. The real one is xsdk's include/xsdk/kernel.h. */
#ifndef DXL_TEST_XSDK_KERNEL_H
#define DXL_TEST_XSDK_KERNEL_H

extern const char *dxl_test_image_name;
#define ExLoadedImageName dxl_test_image_name

#endif
