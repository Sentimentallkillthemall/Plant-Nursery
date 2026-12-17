#include "InvoicePdf.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/NotFoundException.h"

#include <hpdf.h>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <map>
#include <string>
#include <cmath>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

std::string fmtMoney(double v) {
    std::ostringstream ss;
    ss << std::fixed << std::setprecision(2) << v;
    std::string s = ss.str();
    std::string out;
    int dot = (int)s.find('.');
    std::string intPart = dot >= 0 ? s.substr(0, dot) : s;
    std::string frac = dot >= 0 ? s.substr(dot) : "";
    for (int i = 0; i < (int)intPart.size(); ++i) {
        if (i > 0 && (intPart.size() - i) % 3 == 0) out += ' ';
        out += intPart[i];
    }
    return out + frac;
}

std::string numToWordsRu(double value) {
    long long rub = (long long)value;
    long long kop = (long long)std::llround((value - rub) * 100.0);
    if (kop == 100) { ++rub; kop = 0; }
    static const char* ones[] = {"", "один", "два", "три", "четыре", "пять", "шесть", "семь", "восемь", "девять"};
    static const char* teens[] = {"десять", "одиннадцать", "двенадцать", "тринадцать", "четырнадцать", "пятнадцать", "шестнадцать", "семнадцать", "восемнадцать", "девятнадцать"};
    static const char* tens[] = {"", "", "двадцать", "тридцать", "сорок", "пятьдесят", "шестьдесят", "семьдесят", "восемьдесят", "девяносто"};
    static const char* hundreds[] = {"", "сто", "двести", "триста", "четыреста", "пятьсот", "шестьсот", "семьсот", "восемьсот", "девятьсот"};
    auto three = [&](long long n, bool female) -> std::string {
        std::string r;
        long long h = n / 100;
        if (h) { r += hundreds[h]; r += ' '; }
        long long rest = n % 100;
        if (rest >= 10 && rest < 20) {
            if (rest == 10) r += teens[0];
            else r += teens[rest - 10];
            r += ' ';
        } else {
            long long t = rest / 10;
            if (t) { r += tens[t]; r += ' '; }
            long long o = rest % 10;
            if (o) {
                if (female && o == 1) r += "одна";
                else if (female && o == 2) r += "две";
                else r += ones[o];
                r += ' ';
            }
        }
        return r;
    };
    auto plural = [&](long long n, const char* one, const char* few, const char* many) -> std::string {
        long long m100 = n % 100, m10 = n % 10;
        if (m100 >= 11 && m100 <= 19) return many;
        if (m10 == 1) return one;
        if (m10 >= 2 && m10 <= 4) return few;
        return many;
    };
    std::string result;
    long long milliards = rub / 1000000000LL;
    long long millions = (rub / 1000000LL) % 1000;
    long long thousands = (rub / 1000LL) % 1000;
    long long rest = rub % 1000;
    if (milliards) result += three(milliards, false) + plural(milliards, "миллиард", "миллиарда", "миллиардов") + " ";
    if (millions) result += three(millions, false) + plural(millions, "миллион", "миллиона", "миллионов") + " ";
    if (thousands) result += three(thousands, true) + plural(thousands, "тысяча", "тысячи", "тысяч") + " ";
    if (rest || result.empty()) result += three(rest, false);
    result += plural(rub, "рубль", "рубля", "рублей");
    char buf[64];
    std::snprintf(buf, sizeof(buf), " %02lld коп.", kop);
    result += buf;
    if (!result.empty()) {
        unsigned char c = static_cast<unsigned char>(result[0]);
        if (c >= 'a' && c <= 'z') result[0] = static_cast<char>(c - 32);
        else if (c == 0xD0 && result.size() > 1) {
            unsigned char c2 = static_cast<unsigned char>(result[1]);
            if (c2 >= 0xB0 && c2 <= 0xBF) result[1] = static_cast<char>(c2 - 32);
        }
    }
    return result;
}

std::string dateRu(const std::string& iso) {
    if (iso.size() < 10) return iso;
    static const char* months[] = {"Января", "Февраля", "Марта", "Апреля", "Мая", "Июня", "Июля", "Августа", "Сентября", "Октября", "Ноября", "Декабря"};
    int y = std::stoi(iso.substr(0, 4));
    int m = std::stoi(iso.substr(5, 2));
    int d = std::stoi(iso.substr(8, 2));
    std::ostringstream ss;
    ss << "«" << d << "» " << months[m - 1] << " " << y << "г.";
    return ss.str();
}

void errorHandler(HPDF_STATUS error_no, HPDF_STATUS detail_no, void* user_data) {
    (void)user_data;
    std::cerr << "libharu error: " << error_no << " detail: " << detail_no << "\n";
}

bool fileExists(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return in.good();
}

std::filesystem::path exeDirectory() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH];
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len > 0 && len < MAX_PATH) {
        return std::filesystem::path(buf).parent_path();
    }
#endif
    return std::filesystem::current_path();
}

std::string pickFont(const std::string& fileName, const std::string& systemPath) {
    std::filesystem::path dir = exeDirectory();
    std::filesystem::path candidates[] = {
        dir / "assets" / fileName,
        dir / ".." / "assets" / fileName,
        dir / ".." / ".." / "assets" / fileName,
        std::filesystem::path("assets") / fileName,
        std::filesystem::path(systemPath)
    };
    for (const auto& c : candidates) {
        std::error_code ec;
        std::filesystem::path abs = std::filesystem::absolute(c, ec);
        std::string s = ec ? c.string() : abs.string();
        if (fileExists(s)) return s;
    }
    std::cerr << "InvoicePdf: TTF not found: " << fileName
              << " (exe dir: " << dir.string() << ", system: " << systemPath << ")\n";
    return "";
}

void logPdfError(HPDF_Doc pdf, const char* where, const std::string& path) {
    std::cerr << "InvoicePdf: " << where << " failed"
              << " path=" << path
              << " error=0x" << std::hex << (unsigned)HPDF_GetError(pdf)
              << " detail=0x" << (unsigned)HPDF_GetErrorDetail(pdf) << std::dec << "\n";
}

std::string utf8ToCp1251(const std::string& utf8) {
#ifdef _WIN32
    if (utf8.empty()) return utf8;
    int wlen = MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), nullptr, 0);
    if (wlen <= 0) return utf8;
    std::wstring wide((size_t)wlen, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), (int)utf8.size(), wide.data(), wlen);
    int blen = WideCharToMultiByte(1251, 0, wide.c_str(), wlen, nullptr, 0, nullptr, nullptr);
    if (blen <= 0) return utf8;
    std::string out((size_t)blen, '\0');
    WideCharToMultiByte(1251, 0, wide.c_str(), wlen, out.data(), blen, nullptr, nullptr);
    return out;
#else
    return utf8;
#endif
}

void drawText(HPDF_Page page, HPDF_Font font, float size, float x, float y, const std::string& s) {
    std::string cp = utf8ToCp1251(s);
    HPDF_Page_BeginText(page);
    HPDF_Page_SetFontAndSize(page, font, size);
    HPDF_Page_TextOut(page, x, y, cp.c_str());
    HPDF_Page_EndText(page);
}

float textWidthWithFont(HPDF_Page page, HPDF_Font font, float size, const std::string& s) {
    std::string cp = utf8ToCp1251(s);
    HPDF_Page_BeginText(page);
    HPDF_Page_SetFontAndSize(page, font, size);
    float w = HPDF_Page_TextWidth(page, cp.c_str());
    HPDF_Page_EndText(page);
    return w;
}

void drawTextRight(HPDF_Page page, HPDF_Font font, float size, float xRight, float y, const std::string& s) {
    float w = textWidthWithFont(page, font, size, s);
    drawText(page, font, size, xRight - w, y, s);
}

void drawTextCentered(HPDF_Page page, HPDF_Font font, float size, float cx, float y, const std::string& s) {
    float w = textWidthWithFont(page, font, size, s);
    drawText(page, font, size, cx - w * 0.5f, y, s);
}

void drawLine(HPDF_Page page, float x1, float y1, float x2, float y2, float w = 0.7f) {
    HPDF_Page_SetLineWidth(page, w);
    HPDF_Page_MoveTo(page, x1, y1);
    HPDF_Page_LineTo(page, x2, y2);
    HPDF_Page_Stroke(page);
}

void drawRect(HPDF_Page page, float x, float y, float w, float h, bool fillGray = false) {
    if (fillGray) {
        HPDF_Page_SetGrayFill(page, 0.85f);
        HPDF_Page_Rectangle(page, x, y, w, h);
        HPDF_Page_Fill(page);
        HPDF_Page_SetGrayFill(page, 0.0f);
    }
    HPDF_Page_SetLineWidth(page, 0.7f);
    HPDF_Page_Rectangle(page, x, y, w, h);
    HPDF_Page_Stroke(page);
}

void drawHeaderField(HPDF_Page page, HPDF_Font fontR, HPDF_Font fontB, float x, float y, float right,
                     const std::string& label, const std::string& value) {
    drawText(page, fontR, 11, x, y, label);
    float labelW = textWidthWithFont(page, fontR, 11, label);
    float valueX = x + labelW + 4.0f;
    drawText(page, fontB, 11, valueX, y, value);
    drawLine(page, valueX, y - 6, right, y - 6);
}

void drawSignatureRow(HPDF_Page page, HPDF_Font font, float y, const std::string& label, float margin, float right) {
    drawText(page, font, 11, margin, y, label);
    float x = margin + 110.0f;
    float segW = 130.0f;
    float gap = 20.0f;
    const char* subs[3] = {"(подпись)", "(должность)", "(Ф.И.О.)"};
    for (int i = 0; i < 3; ++i) {
        float x2 = x + segW;
        if (x2 > right) x2 = right;
        drawLine(page, x, y + 2, x2, y + 2, 0.7f);
        drawTextCentered(page, font, 7, (x + x2) * 0.5f, y - 10, subs[i]);
        x = x2 + gap;
    }
}

void drawFieldLine(HPDF_Page page, HPDF_Font fontR, HPDF_Font fontB, float x, float y, float right,
                   const std::string& label, const std::string& value) {
    drawText(page, fontR, 10, x, y, label);
    float labelW = textWidthWithFont(page, fontR, 10, label);
    float valueX = x + labelW + 4.0f;
    if (!value.empty()) drawText(page, fontB, 10, valueX, y, value);
    drawLine(page, valueX, y - 4, right, y - 4);
}

std::string pluralRu(int n, const char* one, const char* few, const char* many) {
    int m100 = n % 100, m10 = n % 10;
    if (m100 >= 11 && m100 <= 19) return many;
    if (m10 == 1) return one;
    if (m10 >= 2 && m10 <= 4) return few;
    return many;
}

} // namespace

void InvoicePdf::createInvoice(const Nursery& nursery, int batchId, const std::string& filename) {
    const Batch* batch = nullptr;
    for (const auto& b : nursery.getBatches()) if (b.getId() == batchId) { batch = &b; break; }
    if (!batch) throw NotFoundException("Партия не найдена для накладной");
    const Supplier* sup = nullptr;
    for (const auto& s : nursery.getSuppliers()) if (s.getId() == batch->getSupplierId()) { sup = &s; break; }
    const Variety* var = nullptr;
    for (const auto& v : nursery.getVarieties()) {
        if (v.getId() == batch->getVarietyId()) { var = &v; break; }
    }
    std::string varName = var ? var->getName() : "Растение";
    std::string varType = var ? var->getPlantType() : "";
    std::string varColor = var ? var->getColor() : "";
    std::string supName = sup ? sup->getName() : "Поставщик";
    std::string supPhone = sup ? sup->getPhone() : "";
    std::string supEmail = sup ? sup->getEmail() : "";
    std::string supSpec = sup ? sup->getSpecialization() : "";
    std::string supCountry = sup ? sup->getCountry() : "";
    int qty = batch->getQuantity();
    int defective = batch->getDefectiveCount();
    int goodQty = batch->getGoodCount();
    double total = batch->getPurchaseCost();
    double price = qty > 0 ? total / qty : 0.0;
    double acceptedSum = price * goodQty;
    double defectiveSum = price * defective;
    std::string places;
    {
        std::map<int, int> byLoc;
        for (auto* p : nursery.getPlants()) {
            if (p->getBatchId() == batch->getId() && p->getStatus() != "СПИСАНО" && p->getLocationId() != -1)
                byLoc[p->getLocationId()]++;
        }
        for (const auto& kv : byLoc) {
            std::string name = "место " + std::to_string(kv.first);
            for (const auto& l : nursery.getLocations()) if (l.getId() == kv.first) name = l.getName();
            if (!places.empty()) places += ", ";
            places += name + " — " + std::to_string(kv.second) + " шт";
        }
        if (places.empty()) places = "не размещено";
    }

    std::string fontRPath = pickFont("times.ttf", "C:\\Windows\\Fonts\\times.ttf");
    std::string fontBPath = pickFont("timesbd.ttf", "C:\\Windows\\Fonts\\timesbd.ttf");
    if (fontRPath.empty() || fontBPath.empty()) {
        throw InvalidDataException("Не удалось найти TTF-шрифт Times для PDF-накладной");
    }

    HPDF_Doc pdf = HPDF_New(errorHandler, nullptr);
    if (!pdf) throw InvalidDataException("Не удалось создать PDF-документ");

    const char* fontNameR = HPDF_LoadTTFontFromFile(pdf, fontRPath.c_str(), HPDF_TRUE);
    if (!fontNameR) {
        logPdfError(pdf, "HPDF_LoadTTFontFromFile(times.ttf)", fontRPath);
        HPDF_Free(pdf);
        throw InvalidDataException("Не удалось загрузить TTF-шрифт Times для PDF-накладной: " + fontRPath);
    }
    const char* fontNameB = HPDF_LoadTTFontFromFile(pdf, fontBPath.c_str(), HPDF_TRUE);
    if (!fontNameB) {
        logPdfError(pdf, "HPDF_LoadTTFontFromFile(timesbd.ttf)", fontBPath);
        HPDF_Free(pdf);
        throw InvalidDataException("Не удалось загрузить TTF-шрифт Times Bold для PDF-накладной: " + fontBPath);
    }
    HPDF_Font fontR = HPDF_GetFont(pdf, fontNameR, "CP1251");
    if (!fontR) {
        logPdfError(pdf, "HPDF_GetFont(times.ttf)", fontRPath);
        HPDF_Free(pdf);
        throw InvalidDataException("Не удалось получить шрифт Times для PDF-накладной: " + fontRPath);
    }
    HPDF_Font fontB = HPDF_GetFont(pdf, fontNameB, "CP1251");
    if (!fontB) {
        logPdfError(pdf, "HPDF_GetFont(timesbd.ttf)", fontBPath);
        HPDF_Free(pdf);
        throw InvalidDataException("Не удалось получить шрифт Times Bold для PDF-накладной: " + fontBPath);
    }

    HPDF_Page page = HPDF_AddPage(pdf);
    HPDF_Page_SetSize(page, HPDF_PAGE_SIZE_A4, HPDF_PAGE_PORTRAIT);
    float pageW = HPDF_Page_GetWidth(page);
    float margin = 36.0f;
    float right = pageW - margin;
    float y = 806.0f;

    y -= 16;
    drawTextCentered(page, fontB, 16, pageW * 0.5f, y, "АКТ О ПРИЁМКЕ ПАРТИИ ТОВАРА");
    y -= 20;
    drawTextCentered(page, fontB, 13, pageW * 0.5f, y,
                     "№ " + std::to_string(batchId) + " от " + dateRu(batch->getArrivalDate()));
    y -= 24;
    drawFieldLine(page, fontR, fontB, margin, y, right, "Поставщик:", supName + " (" + supSpec + "), тел. " + supPhone + ", " + supEmail);
    y -= 18;
    drawFieldLine(page, fontR, fontB, margin, y, right, "Страна происхождения:", supCountry);
    y -= 18;
    drawFieldLine(page, fontR, fontB, margin, y, right, "Получатель:", "ООО «Питомник растений», УНП 123456789, г. Минск, ул. Зелёная, 1");
    y -= 18;
    drawFieldLine(page, fontR, fontB, margin, y, right, "Место приёмки:", "г. Минск, ул. Зелёная, 1 (" + places + ")");
    y -= 18;
    drawFieldLine(page, fontR, fontB, margin, y, right, "Основание:", "Договор №45 от " + dateRu(batch->getArrivalDate()));
    y -= 26;

    float tableTop = y;
    float colX[9] = {margin, margin + 26, margin + 166, margin + 221, margin + 251, margin + 311, margin + 371, margin + 431, margin + 478};
    float colW[9] = {26, 140, 55, 30, 60, 60, 60, 47, 45};
    float rowH = 20.0f;
    float tableBottom = tableTop - rowH * 2;
    drawRect(page, margin, tableTop - rowH, right - margin, rowH, true);
    const char* headers[9] = {"№", "Наименование товара", "Страна", "Ед.", "Цена (BYN)", "Отправлено", "Принято", "Сумма", "Брак"};
    for (int i = 0; i < 9; ++i) {
        drawTextCentered(page, fontB, 9, colX[i] + colW[i] * 0.5f, tableTop - 14, headers[i]);
    }
    for (int i = 0; i <= 9; ++i) {
        float lx = (i < 9) ? colX[i] : right;
        drawLine(page, lx, tableTop, lx, tableBottom);
    }
    drawLine(page, margin, tableTop, right, tableTop);
    drawLine(page, margin, tableTop - rowH, right, tableTop - rowH);
    y = tableTop - rowH;
    y -= rowH;
    drawTextCentered(page, fontR, 10, colX[0] + colW[0] * 0.5f, y + 6, "1");
    drawText(page, fontR, 10, colX[1] + 4, y + 6, varName);
    drawTextCentered(page, fontR, 10, colX[2] + colW[2] * 0.5f, y + 6, supCountry);
    drawTextCentered(page, fontR, 10, colX[3] + colW[3] * 0.5f, y + 6, "шт");
    drawTextCentered(page, fontR, 10, colX[4] + colW[4] * 0.5f, y + 6, fmtMoney(price));
    drawTextCentered(page, fontR, 10, colX[5] + colW[5] * 0.5f, y + 6, std::to_string(qty));
    drawTextCentered(page, fontR, 10, colX[6] + colW[6] * 0.5f, y + 6, std::to_string(goodQty));
    drawTextCentered(page, fontR, 10, colX[7] + colW[7] * 0.5f, y + 6, fmtMoney(acceptedSum));
    drawTextCentered(page, fontR, 10, colX[8] + colW[8] * 0.5f, y + 6, std::to_string(defective));
    drawLine(page, margin, y, right, y);
    y -= 26;
    drawText(page, fontB, 10, margin, y, "Итоги приёмки:");
    y -= 18;
    drawText(page, fontR, 10, margin, y,
             "Всего по документам поставщика: " + std::to_string(qty) + " " + pluralRu(qty, "растение", "растения", "растений")
             + " на сумму " + fmtMoney(total) + " (" + numToWordsRu(total) + ")");
    y -= 18;
    drawText(page, fontR, 10, margin, y,
             "Принято на учёт (качественный товар): " + std::to_string(goodQty) + " " + pluralRu(goodQty, "растение", "растения", "растений")
             + " на сумму " + fmtMoney(acceptedSum) + " (" + numToWordsRu(acceptedSum) + ")");
    y -= 18;
    drawText(page, fontR, 10, margin, y,
             "Выявлено брака (подлежит претензии / списанию): " + std::to_string(defective) + " " + pluralRu(defective, "растение", "растения", "растений")
             + " на сумму " + fmtMoney(defectiveSum) + " (" + numToWordsRu(defectiveSum) + ")");
    y -= 30;
    drawSignatureRow(page, fontR, y, "Товар принял", margin, right);
    y -= 26;
    drawText(page, fontB, 10, margin, y, "М. П.");
    y -= 20;
    drawSignatureRow(page, fontR, y, "Приёмку утверждаю", margin, right);
    y -= 26;
    drawText(page, fontB, 10, margin, y, "М. П.");

    HPDF_STATUS saveStatus = HPDF_SaveToFile(pdf, filename.c_str());
    if (saveStatus != HPDF_NOERROR) {
        logPdfError(pdf, "HPDF_SaveToFile", filename);
        HPDF_Free(pdf);
        throw InvalidDataException("Не удалось сохранить PDF-накладную: " + filename);
    }
    HPDF_Free(pdf);
}
