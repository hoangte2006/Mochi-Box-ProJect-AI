#pragma once
// ================================================================
//  GIF_PLAYER.H — Phát GIF từ SD card lên màn hình ILI9341
//  Dùng thư viện AnimatedGIF (bitbank2/AnimatedGIF @ 2.1.1)
// ================================================================
#include <AnimatedGIF.h>
#include <TFT_eSPI.h>
#include <SD.h>
#include "config.h"

// --- Biến toàn cục cho callback (cần static vì callback là C function) ---
static TFT_eSPI*  _gif_tft       = nullptr;
static int        _gif_draw_x    = 0;    // Tọa độ X vẽ GIF trên màn
static int        _gif_draw_y    = 0;    // Tọa độ Y vẽ GIF trên màn
static uint16_t   _gif_linebuf[SCREEN_W]; // Buffer 1 dòng pixel

// ----------------------------------------------------------------
//  Callback: mở file GIF từ SD
// ----------------------------------------------------------------
static void* gifOpenFile(const char* fname, int32_t* pSize) {
    File* f = new File(SD.open(fname, FILE_READ));
    if (!f || !(*f)) {
        Serial.printf("[GIF] Không mở được: %s\n", fname);
        if (f) delete f;
        return nullptr;
    }
    *pSize = f->size();
    Serial.printf("[GIF] Mở: %s (%d bytes)\n", fname, *pSize);
    return (void*)f;
}

// ----------------------------------------------------------------
//  Callback: đóng file
// ----------------------------------------------------------------
static void gifCloseFile(void* pHandle) {
    File* f = (File*)pHandle;
    if (f) {
        f->close();
        delete f;
    }
}

// ----------------------------------------------------------------
//  Callback: đọc dữ liệu
// ----------------------------------------------------------------
static int32_t gifReadFile(GIFFILE* pFile, uint8_t* pBuf, int32_t iLen) {
    File* f = (File*)pFile->fHandle;
    return (int32_t)f->read(pBuf, iLen);
}

// ----------------------------------------------------------------
//  Callback: seek
// ----------------------------------------------------------------
static int32_t gifSeekFile(GIFFILE* pFile, int32_t iPosition) {
    File* f = (File*)pFile->fHandle;
    f->seek(iPosition);
    return iPosition;
}

// ----------------------------------------------------------------
//  Callback: vẽ từng dòng pixel lên màn hình
// ----------------------------------------------------------------
static void gifDraw(GIFDRAW* pDraw) {
    if (!_gif_tft) return;

    uint8_t* src = pDraw->pPixels;
    uint16_t* pal = pDraw->pPalette;
    int iWidth   = pDraw->iWidth;
    int y        = _gif_draw_y + pDraw->iY + pDraw->y;

    // Disposal method 2: fill transparent với màu nền
    if (pDraw->ucDisposalMethod == 2) {
        for (int x = 0; x < iWidth; x++)
            if (src[x] == pDraw->ucTransparent)
                src[x] = pDraw->ucBackground;
        pDraw->ucHasTransparency = 0;
    }

    // Chuyển palette index → RGB565
    if (pDraw->ucHasTransparency) {
        // Xử lý transparency: bỏ qua pixel trong suốt
        uint8_t ucTransparent = pDraw->ucTransparent;
        int x = 0;
        while (x < iWidth) {
            // Tìm run opaque pixels
            int start = x;
            while (x < iWidth && src[x] != ucTransparent) {
                _gif_linebuf[x - start] = pal[src[x]];
                x++;
            }
            int count = x - start;
            if (count > 0) {
                _gif_tft->setAddrWindow(_gif_draw_x + pDraw->iX + start, y, count, 1);
                _gif_tft->pushColors(_gif_linebuf, count, true);
            }
            // Skip transparent pixels
            while (x < iWidth && src[x] == ucTransparent) x++;
        }
    } else {
        // Không có transparency: vẽ cả dòng
        for (int x = 0; x < iWidth; x++)
            _gif_linebuf[x] = pal[src[x]];
        _gif_tft->setAddrWindow(_gif_draw_x + pDraw->iX, y, iWidth, 1);
        _gif_tft->pushColors(_gif_linebuf, iWidth, true);
    }
}

// ================================================================
//  Class GifPlayer
// ================================================================
class GifPlayer {
public:
    // ----------------------------------------------------------------
    //  Khởi tạo, truyền vào TFT reference
    // ----------------------------------------------------------------
    void begin(TFT_eSPI* tft) {
        _gif_tft = tft;
        _gif.begin(GIF_PALETTE_RGB565_BE);
        Serial.println("[GIF] Player sẵn sàng");
    }

    // ----------------------------------------------------------------
    //  Bắt đầu phát GIF mới (gọi 1 lần khi đổi GIF)
    //  Trả về true nếu mở thành công
    // ----------------------------------------------------------------
    bool load(const char* path) {
        // Nếu đang phát GIF này rồi thì thôi
        if (_currentPath == path && _loaded) return true;

        // Đóng GIF cũ
        unload();

        if (!_gif.open(path, gifOpenFile, gifCloseFile, gifReadFile, gifSeekFile, gifDraw)) {
            Serial.printf("[GIF] Lỗi mở: %s\n", path);
            _loaded = false;
            return false;
        }

        // Tính tọa độ để căn giữa GIF trong vùng GIF_AREA
        int gw = _gif.getCanvasWidth();
        int gh = _gif.getCanvasHeight();
        _gif_draw_x = (SCREEN_W - gw) / 2;
        _gif_draw_y = GIF_AREA_Y + (GIF_AREA_H - gh) / 2;
        // Clamp để không ra ngoài màn
        if (_gif_draw_x < 0) _gif_draw_x = 0;
        if (_gif_draw_y < GIF_AREA_Y) _gif_draw_y = GIF_AREA_Y;

        Serial.printf("[GIF] Loaded: %s (%dx%d) tại (%d,%d)\n",
                      path, gw, gh, _gif_draw_x, _gif_draw_y);

        _currentPath = String(path);
        _loaded = true;
        return true;
    }

    // ----------------------------------------------------------------
    //  Gọi trong loop() - phát 1 frame mỗi lần, không blocking
    //  Trả về false nếu GIF chưa được load
    // ----------------------------------------------------------------
    bool update() {
        if (!_loaded) return false;

        int frameDelay = 0;
        bool hasMore = _gif.playFrame(false, &frameDelay);

        if (!hasMore) {
            // Hết GIF → rewind để loop
            _gif.reset();
        }
        return true;
    }

    // ----------------------------------------------------------------
    //  Kết hợp load + update — dùng được khi state thay đổi
    //  Gọi trong loop với path tương ứng state hiện tại
    // ----------------------------------------------------------------
    void play(const char* path) {
        if (!load(path)) {
            // Nếu load thất bại, hiện thông báo nhỏ
            _gif_tft->fillRect(0, GIF_AREA_Y, SCREEN_W, GIF_AREA_H, COL_BG);
            _gif_tft->setTextColor(COL_RED);
            _gif_tft->setTextDatum(MC_DATUM);
            _gif_tft->drawString("GIF not found", SCREEN_W/2, GIF_AREA_Y + GIF_AREA_H/2, 2);
            return;
        }
        update();
    }

    // ----------------------------------------------------------------
    //  Đóng GIF hiện tại
    // ----------------------------------------------------------------
    void unload() {
        if (_loaded) {
            _gif.close();
            _loaded = false;
            _currentPath = "";
        }
    }

    bool isLoaded() { return _loaded; }
    String currentPath() { return _currentPath; }

private:
    AnimatedGIF _gif;
    String      _currentPath = "";
    bool        _loaded = false;
};
