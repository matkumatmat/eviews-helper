/* emf2png: render an Enhanced Metafile to PNG with the host GDI engine.
   Usage: emf2png <input.emf> <output.png> [scale]  (exit 2 = BMP fallback) */
#include <windows.h>
#include <gdiplus.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

static int write_bmp(const char *path, HDC hdc, HBITMAP hbmp, int w, int h)
{
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof(bi));
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    int stride = w * 4;
    char *bits = (char *)malloc((size_t)stride * h);
    if (!bits) return 0;
    if (!GetDIBits(hdc, hbmp, 0, h, bits, &bi, DIB_RGB_COLORS)) { free(bits); return 0; }
    BITMAPFILEHEADER fh;
    fh.bfType = 0x4D42;
    fh.bfOffBits = sizeof(fh) + sizeof(BITMAPINFOHEADER);
    fh.bfSize = fh.bfOffBits + (DWORD)stride * h;
    fh.bfReserved1 = fh.bfReserved2 = 0;
    FILE *f = fopen(path, "wb");
    if (!f) { free(bits); return 0; }
    fwrite(&fh, sizeof(fh), 1, f);
    fwrite(&bi.bmiHeader, sizeof(BITMAPINFOHEADER), 1, f);
    fwrite(bits, 1, (size_t)stride * h, f);
    fclose(f);
    free(bits);
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 3) { fprintf(stderr, "usage: emf2png <in.emf> <out.png> [scale]\n"); return 64; }
    double scale = argc > 3 ? atof(argv[3]) : 3.0;
    if (scale <= 0) scale = 3.0;

    HENHMETAFILE hemf = GetEnhMetaFileA(argv[1]);
    if (!hemf) { fprintf(stderr, "GetEnhMetaFile failed\n"); return 1; }
    ENHMETAHEADER hdr;
    if (!GetEnhMetaFileHeader(hemf, sizeof(hdr), &hdr)) { fprintf(stderr, "header failed\n"); return 1; }
    double wmm = (hdr.rclFrame.right - hdr.rclFrame.left) / 100.0;
    double hmm = (hdr.rclFrame.bottom - hdr.rclFrame.top) / 100.0;
    int W = (int)lround(wmm * 96.0 / 25.4 * scale);
    int H = (int)lround(hmm * 96.0 / 25.4 * scale);
    if (W < 1 || H < 1 || W > 20000 || H > 20000) { fprintf(stderr, "bad size %dx%d\n", W, H); return 1; }

    HDC screen = GetDC(NULL);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP hbmp = CreateCompatibleBitmap(screen, W, H);
    HGDIOBJ old = SelectObject(mem, hbmp);
    RECT rc = {0, 0, W, H};
    FillRect(mem, &rc, (HBRUSH)GetStockObject(WHITE_BRUSH));
    if (!PlayEnhMetaFile(mem, hemf, &rc)) { fprintf(stderr, "PlayEnhMetaFile failed\n"); return 1; }

    int rc_out = 0;
    struct GdiplusStartupInput gpsi;
    ULONG_PTR token = 0;
    ZeroMemory(&gpsi, sizeof(gpsi));
    gpsi.GdiplusVersion = 1;
    if (GdiplusStartup(&token, &gpsi, NULL) == Ok) {
        GpBitmap *bmp = NULL;
        CLSID png = {0x557CF406, 0x1A04, 0x11D3, {0x9A, 0x73, 0x00, 0x00, 0xF8, 0x1E, 0xF3, 0x2E}};
        WCHAR wout[MAX_PATH];
        MultiByteToWideChar(CP_ACP, 0, argv[2], -1, wout, MAX_PATH);
        if (GdipCreateBitmapFromHBITMAP(hbmp, NULL, &bmp) == Ok && bmp) {
            GpStatus st = GdipSaveImageToFile((GpImage *)bmp, wout, &png, NULL);
            DWORD attr = GetFileAttributesA(argv[2]);
            if (st != Ok || attr == INVALID_FILE_ATTRIBUTES) {
                fprintf(stderr, "PNG save unreliable (status %d, attr %lu), BMP fallback\n", (int)st, (unsigned long)attr);
                rc_out = 2;
            }
            GdipDisposeImage((GpImage *)bmp);
        } else { fprintf(stderr, "GdipCreateBitmapFromHBITMAP failed, BMP fallback\n"); rc_out = 2; }
        GdiplusShutdown(token);
    } else {
        fprintf(stderr, "GdiplusStartup failed, BMP fallback\n");
        rc_out = 2;
    }
    if (rc_out == 2 && !write_bmp(argv[2], mem, hbmp, W, H)) rc_out = 1;

    SelectObject(mem, old);
    DeleteObject(hbmp);
    DeleteDC(mem);
    ReleaseDC(NULL, screen);
    DeleteEnhMetaFile(hemf);
    printf("rendered %dx%d scale %.2f -> %s\n", W, H, scale, argv[2]);
    fflush(stdout);
    if (rc_out == 0) ExitProcess(0);
    return rc_out;
}
