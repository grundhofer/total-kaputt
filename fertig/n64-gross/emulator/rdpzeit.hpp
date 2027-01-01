#pragma once
// Zeitmodell des RDP nach Messungen an einer echten Konsole (NTSC, 4 MB, Zaehler DPC_PIPEBUSY).
//
// Herkunft: dacolera/playtendo, src/cores/pandora/rdp_timing.cpp, geholt am 31.12.2026, BSD-3-Clause.
// Geaendert fuer Bruchlast: nur Namensraum, Kommentare und der Zustandsabgleich mit dem fremden
// Emulator; Zahlen und Formeln sind unveraendert. Einheit: RCP-Takte (62,5 MHz).
//
// Kurzfassung: 2,7 je 64-Bit-Befehlswort, 11 je Primitiv, SYNC_PIPE/TILE/LOAD 50/33/25,
// LOAD_BLOCK 15 + 0,43 je Byte. Fuellen, Kopieren und 16-Bit-Zeilen ohne Z aus Tabellen.
// Sonst je Zeile: 14 (+12 Bild lesen, +8 Z) + Pixel * max(1 oder 2, Speicher), mit Z mindestens 62.
// Speicher je Pixel bei 16 Bit: Farbe schreiben 0,92, lesen 1,13, Z lesen 1,31, Z schreiben 0,61;
// liegen Farbe und Z in derselben 1-MB-Bank, kommen 0,75 dazu.
// Nicht enthalten: Bremse durch gleichzeitige CPU-Zugriffe, Rabatt fuer durchgefallene Z-Tests.
//
/*
BSD 3-Clause License

Copyright (c) 2026, dacolera
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

3. Neither the name of the copyright holder nor the names of its
   contributors may be used to endorse or promote products derived from
   this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace konsole {

struct RdpTiming {
  uint32_t cost(const uint64_t* w, uint32_t op);
  static constexpr uint32_t kStartLatency = 54;
  uint8_t traffic_ = 0, banks_ = 0;
private:
  uint64_t other_modes_ = 0;
  uint32_t ci_size_ = 0, ci_width_ = 1, ci_addr_ = 0, zi_addr_ = 0, ti_size_ = 0, ti_width_ = 1, ti_addr_ = 0;
  uint32_t sc_xh_ = 0, sc_yh_ = 0, sc_xl_ = 0, sc_yl_ = 0;
  double frac_ = 0;
  uint32_t fill_page_ = ~0u;
  void draw_traffic();
  double line(double px, bool rect) const;
  uint32_t whole(double c);
};

static inline int32_t sext(uint32_t v, int n) { return int32_t(v << (32 - n)) >> (32 - n); }
static inline uint32_t bits(uint64_t w, int lo, int n) { return uint32_t(w >> lo) & ((1u << n) - 1); }

constexpr double kWord = 2.7;
constexpr double kPrim = 11.0;
constexpr double kOnePrim = 48.0;
constexpr double kLoadByte = 0.43, kLoadRow = 6.0, kLoadLatency = 20.6;
constexpr double kLoadBlock = 17.0;
static double load_tile_row(uint64_t addr, uint64_t bytes) {
    const uint64_t touched = ((addr + bytes - 1) >> 6) - (addr >> 6) + 1, least = (bytes + 63) >> 6;
    if ((addr & 31) == 0 && touched == least) {
        const uint64_t rem = bytes & 63;
        return 6.3 + 27.2 * double(least) - ((rem != 0 && rem <= 32) ? 4.3 : 0.0);
    }
    return 25.1 + 0.42 * double(bytes);
}

uint32_t RdpTiming::whole(double c) {
    frac_ += c;
    const uint32_t r = uint32_t(frac_);
    frac_ -= r;
    return r;
}

static double fill_row(double bytes) {
    if (bytes <= 16) return 9.9 + 0.194 * bytes;
    if (bytes <= 32) return 13.0 + 0.194 * (bytes - 16);
    if (bytes <= 64) return 16.1 + 0.256 * (bytes - 32);
    if (bytes <= 128) return 24.3 + 0.219 * (bytes - 64);
    return 38.3 + 0.2975 * (bytes - 128);
}

constexpr int kRowN = 9;
struct RowTable { double c[kRowN]; };
constexpr double kRowPx[kRowN] = {1, 2, 4, 8, 16, 32, 128, 320, 640};
constexpr RowTable kRow1c = {{13.4, 13.4, 16.5, 23.0, 29.1, 45.7, 144.9, 345.0, 679.4}};
constexpr RowTable kRow1cImrd = {{40.1, 45.0, 47.1, 44.7, 60.2, 94.9, 280.8, 693.3, 1384.9}};
constexpr RowTable kRow2c = {{13.4, 16.5, 18.5, 22.7, 47.1, 78.2, 273.2, 662.3, 1321.6}};
constexpr RowTable kRow2cImrd = {{40.3, 45.3, 47.4, 49.1, 58.5, 113.8, 294.7, 687.7, 1347.4}};
constexpr RowTable kRowCopy = {{21.0, 21.0, 21.0, 20.8, 20.9, 27.6, 86.8, 212.8, 425.3}};
struct ZNarrow { double c[5]; };
constexpr ZNarrow kZ1c = {{28.9, 34.2, 34.9, 29.3, 47.8}};
constexpr ZNarrow kZ1cCmp = {{47.3, 53.6, 55.6, 50.0, 67.5}};
constexpr ZNarrow kZ1cImrd = {{53.9, 57.8, 54.2, 56.4, 77.7}};
constexpr ZNarrow kZ2c = {{34.2, 34.6, 28.4, 29.0, 50.4}};
constexpr ZNarrow kZ2cImrd = {{52.0, 52.0, 54.0, 56.1, 80.4}};
struct GameRow { double row, px, wide; };
constexpr GameRow kGameFlat[2] = {{-5.5, 0.29, 0.11}, {-5.8, 0.40, 0.41}};
constexpr GameRow kGameZ[4] = {{6.0, 0.88, 1.3}, {28.0, 0.0, 1.5}, {22.0, 0.56, 1.1}, {22.0, 0.19, 0.5}};
constexpr double kGameZEmpty = -10.0;
static double z_narrow(const ZNarrow& t, double px, double at32) {
    if (px <= 1.0) return t.c[0];
    if (px >= 16.0) return t.c[4] + (at32 - t.c[4]) * (px - 16.0) / 16.0;
    int i = 0;
    double lo = 1.0;
    while (px > lo * 2) lo *= 2, ++i;
    return t.c[i] + (t.c[i + 1] - t.c[i]) * (px - lo) / lo;
}
static double row_table(const RowTable& t, double px) {
    int i = 0;
    while (i < kRowN - 2 && px > kRowPx[i + 1]) ++i;
    const double c = t.c[i] + (t.c[i + 1] - t.c[i]) * (px - kRowPx[i]) / (kRowPx[i + 1] - kRowPx[i]);
    return c > 1.0 ? c : 1.0;
}

double RdpTiming::line(double px, bool rect) const {
    const uint32_t cycle = uint32_t(other_modes_ >> 52) & 3;
    const double bytes = ci_size_ == 3 ? 4.0 : ci_size_ == 2 ? 2.0 : 1.0;
    if (cycle == 3) return fill_row(bytes * px);
    if (cycle == 2) return ci_size_ == 2 ? row_table(kRowCopy, px) : 8.0 + 0.29 * bytes * px;
    const double sz = bytes / 2;
    const bool imrd = other_modes_ & 0x40, zr = other_modes_ & 0x10, zw = other_modes_ & 0x20;
    if (ci_size_ == 2 && !zr && !zw) {
        const double c = row_table(cycle == 1 ? (imrd ? kRow2cImrd : kRow2c) : (imrd ? kRow1cImrd : kRow1c), px);
        if (rect || px < 0.01) return c;
        const GameRow& g = kGameFlat[imrd ? 1 : 0];
        return std::max(c + g.row + g.px * px - g.wide * std::max(px - 32.0, 0.0), 4.0);
    }
    double mem = 0.92 * sz;
    double base = 14.0;
    if (imrd) {
        mem += 1.13 * sz;
        base += 12.0;
    }
    if (zr) mem += 1.31;
    if (zw) mem += 0.61;
    if (zr || zw) {
        base += 8.0;
        if ((ci_addr_ >> 20) == (zi_addr_ >> 20)) mem += zw ? 0.75 : 0.33;
    }
    const double pipe = cycle == 1 ? 2.0 : 1.0;
    const double slope = std::max(pipe, mem);
    const bool game = zr && !rect;
    const GameRow& g = kGameZ[(cycle == 1 ? 2 : 0) + (imrd ? 1 : 0)];
    const double extra = !game ? 0.0 : px < 0.01 ? kGameZEmpty : g.row + g.px * px;
    if ((zr || zw) && ci_size_ == 2 && px < 32.0) {
        const ZNarrow& t = cycle == 1 ? (imrd ? kZ2cImrd : kZ2c) : imrd ? kZ1cImrd : (zr && !zw) ? kZ1cCmp : kZ1c;
        return z_narrow(t, px, std::max(base + 32.0 * slope, 62.0)) + extra;
    }
    double c = base + px * slope;
    if (game && px > 32.0) c -= (px - 32.0) * std::min(g.wide, slope - 1.0);
    return ((zr || zw) ? std::max(c, 62.0) : c) + extra;
}

void RdpTiming::draw_traffic() {
    const uint32_t cycle = uint32_t(other_modes_ >> 52) & 3;
    const uint8_t cb = uint8_t(1u << ((ci_addr_ >> 20) & 7));
    if (cycle >= 2) {
        traffic_ = 1;
        banks_ = cb;
        return;
    }
    const bool z = other_modes_ & 0x30;
    traffic_ = (z || (other_modes_ & 0x40)) ? 2 : 1;
    banks_ = uint8_t(cb | (z ? 1u << ((zi_addr_ >> 20) & 7) : 0));
}

uint32_t RdpTiming::cost(const uint64_t* w, uint32_t op) {
    const uint64_t w0 = w[0];
    traffic_ = 0;
    banks_ = 0;
    const double sx0 = double(sc_xh_) / 4, sx1 = double(sc_xl_) / 4;
    const double sy0 = double(sc_yh_) / 4, sy1 = double(sc_yl_) / 4;
    const uint32_t cycle = uint32_t(other_modes_ >> 52) & 3;
    const double after = (other_modes_ >> 55) & 1 ? kOnePrim : 0;
    switch (op) {
    case 0x27: return whole(50);
    case 0x28: return whole(33);
    case 0x26: return whole(25);
    case 0x2D: sc_xh_ = bits(w0, 44, 12); sc_yh_ = bits(w0, 32, 12); sc_xl_ = bits(w0, 12, 12); sc_yl_ = bits(w0, 0, 12); break;
    case 0x2F: other_modes_ = w0 & 0x00FFFFFFFFFFFFFFull; break;
    case 0x3D: ti_size_ = bits(w0, 51, 2); ti_width_ = bits(w0, 32, 10) + 1; ti_addr_ = bits(w0, 0, 26); break;
    case 0x3E: zi_addr_ = bits(w0, 0, 26); break;
    case 0x3F: ci_size_ = bits(w0, 51, 2); ci_width_ = bits(w0, 32, 10) + 1; ci_addr_ = bits(w0, 0, 26); break;
    case 0x08: case 0x09: case 0x0A: case 0x0B: case 0x0C: case 0x0D: case 0x0E: case 0x0F: {
        const double yl = sext(bits(w0, 32, 14), 14) / 4.0, ym = sext(bits(w0, 16, 14), 14) / 4.0, yh = sext(bits(w0, 0, 14), 14) / 4.0;
        auto fx = [](uint64_t v) { return double(int32_t(uint32_t(v))) / 65536.0; };
        const double xl = fx(w[1] >> 32), dxl = fx(w[1]), xh = fx(w[2] >> 32), dxh = fx(w[2]), xm = fx(w[3] >> 32), dxm = fx(w[3]);
        const double rows = std::floor(std::max(0.0, std::min(yl, sy1) - std::max(yh, sy0)));
        const double skipped = std::max(0.0, std::min(yl, sy0) - yh);
        const uint32_t words = 4 + ((op & 4) ? 8 : 0) + ((op & 2) ? 8 : 0) + ((op & 1) ? 2 : 0);
        double span = 0.0;
        if (rows > 0) {
            const double ytop = std::max(yh, sy0);
            for (int r = 0, n = int(rows); r < n; ++r) {
                const double yc = ytop + r + 0.5;
                const double xa = xh + dxh * (yc - yh);
                const double xb = yc < ym ? xm + dxm * (yc - yh) : xl + dxl * (yc - ym);
                const double lo = std::max(std::min(xa, xb), sx0), hi = std::min(std::max(xa, xb), sx1);
                span += line(std::max(hi - lo, 0.0), false);
            }
        }
        if (span > 0) draw_traffic();
        return whole(kPrim + kWord * words + after + skipped + span);
    }
    case 0x24: case 0x25: case 0x36: {
        double x0 = bits(w0, 12, 12) / 4.0, y0 = bits(w0, 0, 12) / 4.0, x1 = bits(w0, 44, 12) / 4.0, y1 = bits(w0, 32, 12) / 4.0;
        int64_t yq0 = int64_t(bits(w0, 0, 12)), yq1 = int64_t(bits(w0, 32, 12));
        if (cycle >= 2) {
            x1 += 1;
            y1 += 1;
            yq1 = (yq1 & ~int64_t(3)) + 4;
        }
        yq0 = std::max(yq0, int64_t(sy0 * 4));
        yq1 = std::min(yq1, int64_t(sy1 * 4));
        x0 = std::max(x0, sx0);
        x1 = std::min(x1, sx1);
        y0 = std::max(y0, sy0);
        y1 = std::min(y1, sy1);
        const double words = op == 0x36 ? 1 : 2;
        if (x1 <= x0 || y1 <= y0) return whole(kPrim + kWord * words);
        const double rows = yq1 > yq0 ? double(((yq1 - 1) >> 2) - (yq0 >> 2) + 1) : 0.0;
        draw_traffic();
        if (cycle == 3) {
            const uint32_t bpp = ci_size_ == 3 ? 4 : ci_size_ == 2 ? 2 : 1;
            const uint32_t stride = ci_width_ * bpp, xs = uint32_t(x0) * bpp;
            uint32_t a = ci_addr_ + uint32_t(y0) * stride + xs, changes = 0;
            for (uint32_t r = 0, n = uint32_t(rows); r < n; ++r, a += stride) {
                changes += (a >> 11) != fill_page_;
                fill_page_ = a >> 11;
            }
            const double c = 1.8 + rows * fill_row(double(x1 - x0) * bpp) + 5.5 * changes;
            return whole(after + std::max(24.0, c));
        }
        return whole(kPrim + kWord * words + after + rows * line(x1 - x0, true));
    }
    case 0x33: case 0x34: case 0x30:
        traffic_ = 2;
        banks_ = uint8_t(1u << ((ti_addr_ >> 20) & 7));
        break;
    default:
        break;
    }
    switch (op) {
    case 0x33: {
        const uint64_t texels = (bits(w0, 12, 12) - bits(w0, 44, 12) + 1) & 0xFFF;
        const uint64_t bytes = (texels << ti_size_) / 2;
        return whole(kWord + 12.0 + kLoadByte * double(bytes) + ((ti_addr_ & 63) ? kLoadBlock : 0.0));
    }
    case 0x34: {
        const uint64_t s0 = bits(w0, 44, 12) >> 2, t0 = bits(w0, 32, 12) >> 2, s1 = bits(w0, 12, 12) >> 2, t1 = bits(w0, 0, 12) >> 2;
        const uint64_t cols = s1 >= s0 ? s1 - s0 + 1 : 1, lines = t1 >= t0 ? t1 - t0 + 1 : 1;
        const double row_bytes = double((cols << ti_size_) / 2);
        const uint64_t stride = (uint64_t(ti_width_) << ti_size_) / 2, rb = (cols << ti_size_) / 2;
        if (rb < 32) return whole(kWord + double(lines) * (kLoadRow + std::max(row_bytes * kLoadByte, kLoadLatency)));
        double sum = 0.0;
        for (uint64_t l = 0; l < lines; ++l) sum += load_tile_row(ti_addr_ + (t0 + l) * stride + ((s0 << ti_size_) / 2), rb);
        return whole(kWord + sum);
    }
    case 0x30: {
        const uint64_t s0 = bits(w0, 44, 12) >> 2, s1 = bits(w0, 12, 12) >> 2;
        const uint64_t n = s1 >= s0 ? s1 - s0 + 1 : 1;
        return whole(kWord + 32.4 + 1.1 * double(n));
    }
    default:
        break;
    }
    return whole(kWord);
}

} // namespace konsole
