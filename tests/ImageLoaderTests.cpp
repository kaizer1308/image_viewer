// tests for image loading stuff

#include "TestFramework.hpp"
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <fstream>
#include <filesystem>

#pragma comment(lib, "gdiplus.lib")

namespace fs = std::filesystem;

// copy of the format check from the main app so we can test it
namespace ImageLoaderTests {

bool IsSupportedFormat(const std::wstring& path) {
    std::wstring ext = path.substr(path.find_last_of(L'.'));
    std::transform(ext.begin(), ext.end(), ext.begin(), ::towlower);
    return ext == L".jpg" || ext == L".jpeg" || ext == L".png" || 
           ext == L".bmp" || ext == L".gif" || ext == L".tiff" || 
           ext == L".tif" || ext == L".ico" || ext == L".wmf" || ext == L".emf";
}

bool LoadImageTest(const std::wstring& path) {
    std::unique_ptr<Gdiplus::Image> image(Gdiplus::Image::FromFile(path.c_str()));
    return image && image->GetLastStatus() == Gdiplus::Ok;
}

}

TEST(SupportedFormat_JPG) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.jpg"));
}

TEST(SupportedFormat_JPEG) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.jpeg"));
}

TEST(SupportedFormat_PNG) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.png"));
}

TEST(SupportedFormat_BMP) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.bmp"));
}

TEST(SupportedFormat_GIF) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.gif"));
}

TEST(SupportedFormat_TIFF) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.tiff"));
}

TEST(SupportedFormat_TIF) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.tif"));
}

TEST(SupportedFormat_ICO) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.ico"));
}

TEST(UnsupportedFormat_TXT) {
    EXPECT_FALSE(ImageLoaderTests::IsSupportedFormat(L"test.txt"));
}

TEST(UnsupportedFormat_PDF) {
    EXPECT_FALSE(ImageLoaderTests::IsSupportedFormat(L"test.pdf"));
}

TEST(UnsupportedFormat_DOC) {
    EXPECT_FALSE(ImageLoaderTests::IsSupportedFormat(L"test.doc"));
}

TEST(UnsupportedFormat_EXE) {
    EXPECT_FALSE(ImageLoaderTests::IsSupportedFormat(L"test.exe"));
}

TEST(SupportedFormat_CaseInsensitive_JPG) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.JPG"));
}

TEST(SupportedFormat_CaseInsensitive_PNG) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.PNG"));
}

TEST(SupportedFormat_CaseInsensitive_Mixed) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"test.JpG"));
}

TEST(SupportedFormat_WithPath) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"C:\\Users\\test\\image.jpg"));
}

TEST(SupportedFormat_WithUnixPath) {
    EXPECT_TRUE(ImageLoaderTests::IsSupportedFormat(L"/path/to/image.png"));
}

TEST(LoadImage_NonExistentFile) {
    EXPECT_FALSE(ImageLoaderTests::LoadImageTest(L"nonexistent_file_12345.jpg"));
}

TEST(LoadImage_InvalidFile) {
    std::wstring testFile = L"test_invalid.txt";
    std::ofstream ofs(testFile);
    ofs << "This is not an image";
    ofs.close();
    EXPECT_FALSE(ImageLoaderTests::LoadImageTest(testFile));
    fs::remove(testFile);
}

TEST(ZoomClamp_Min) {
    float zoom = 0.05f;
    float MIN_ZOOM = 0.1f;
    float MAX_ZOOM = 20.0f;
    float result = max(min(zoom, MAX_ZOOM), MIN_ZOOM);
    EXPECT_EQ(result, MIN_ZOOM);
}

TEST(ZoomClamp_Max) {
    float zoom = 25.0f;
    float MIN_ZOOM = 0.1f;
    float MAX_ZOOM = 20.0f;
    float result = max(min(zoom, MAX_ZOOM), MIN_ZOOM);
    EXPECT_EQ(result, MAX_ZOOM);
}

TEST(ZoomClamp_Normal) {
    float zoom = 1.5f;
    float MIN_ZOOM = 0.1f;
    float MAX_ZOOM = 20.0f;
    float result = max(min(zoom, MAX_ZOOM), MIN_ZOOM);
    EXPECT_EQ(result, 1.5f);
}

int main() {
    Gdiplus::GdiplusStartupInput gdiplusStartupInput;
    ULONG_PTR gdiplusToken;
    Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusStartupInput, nullptr);
    int result = TestFramework::TestRunner::instance().run();
    Gdiplus::GdiplusShutdown(gdiplusToken);
    return result;
}
