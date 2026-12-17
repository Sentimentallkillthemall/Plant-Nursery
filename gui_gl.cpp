#include "Nursery.h"
#include "FileManager.h"
#include "Utils.h"
#include "Tree.h"
#include "Flower.h"
#include "Shrub.h"
#include "exceptions/NurseryException.h"
#include "exceptions/IndexException.h"
#include "exceptions/EmptyException.h"
#include "exceptions/NotFoundException.h"
#include "exceptions/DuplicateException.h"
#include "exceptions/InvalidDataException.h"
#include "exceptions/InvalidInputException.h"
#include "exceptions/InvalidOperationException.h"
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_opengl3.h"
#include <GL/gl.h>
#include <GL/glu.h>
#include <windows.h>
#include <sstream>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

typedef BOOL (WINAPI *PFNWGLSWAPINTERVALEXTPROC)(int interval);

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

static Nursery nursery;
static std::map<int, GLuint> varietyTextures;
static std::map<int, std::string> varietyImagePaths = {
    {1, "assets/monstera.jpg"},
    {2, "assets/ficus.jpg"},
    {3, "assets/sansevieria.jpg"},
    {4, "assets/zz-plant-gray-pot.jpg"},
    {5, "assets/orchid.jpg"},
    {6, "assets/pothos.jpg"}
};
static char varietyImageBuf[256] = "";

static bool PickImageFile(char* outBuf, size_t outSize) {
    OPENFILENAMEW ofn{};
    wchar_t fileName[MAX_PATH] = L"";
    wchar_t initialDir[MAX_PATH] = L"";
    wchar_t exePath[MAX_PATH] = L"";
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) > 0) {
        std::wstring exe(exePath);
        size_t slash = exe.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            std::wstring dir = exe.substr(0, slash);
            std::wstring candidate = dir + L"\\..\\Растения";
            if (GetFileAttributesW(candidate.c_str()) != INVALID_FILE_ATTRIBUTES) {
                wcscpy_s(initialDir, candidate.c_str());
            } else {
                candidate = dir + L"\\Растения";
                if (GetFileAttributesW(candidate.c_str()) != INVALID_FILE_ATTRIBUTES) {
                    wcscpy_s(initialDir, candidate.c_str());
                }
            }
        }
    }
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrInitialDir = initialDir[0] != L'\0' ? initialDir : nullptr;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    ofn.lpstrFilter = L"Images (*.jpg;*.jpeg;*.png;*.bmp)\0*.jpg;*.jpeg;*.png;*.bmp\0All files (*.*)\0*.*\0";
    ofn.lpstrTitle = L"Выберите фото растения";
    if (!GetOpenFileNameW(&ofn)) return false;
    int len = WideCharToMultiByte(CP_UTF8, 0, fileName, -1, outBuf, (int)outSize - 1, nullptr, nullptr);
    if (len <= 0) return false;
    outBuf[outSize - 1] = '\0';
    return true;
}

static GLuint LoadTexture(const char* path) {
    int w, h, channels;
    unsigned char* data = nullptr;
#ifdef _WIN32
    int wlen = MultiByteToWideChar(CP_UTF8, 0, path, -1, nullptr, 0);
    if (wlen > 0) {
        std::wstring widePath((size_t)wlen, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, path, -1, widePath.data(), wlen);
        FILE* f = _wfopen(widePath.c_str(), L"rb");
        if (f) {
            data = stbi_load_from_file(f, &w, &h, &channels, 4);
            std::fclose(f);
        }
    }
#endif
    if (!data) data = stbi_load(path, &w, &h, &channels, 4);
    if (!data) {
        std::fprintf(stderr, "LoadTexture failed: %s (%s)\n", path, stbi_failure_reason() ? stbi_failure_reason() : "?");
        return 0;
    }
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);
    return tex;
}

static GLuint GetVarietyTexture(int varietyId) {
    auto it = varietyTextures.find(varietyId);
    if (it != varietyTextures.end() && it->second != 0) return it->second;
    auto pit = varietyImagePaths.find(varietyId);
    if (pit == varietyImagePaths.end()) return 0;
    GLuint tex = LoadTexture(pit->second.c_str());
    if (tex != 0) varietyTextures[varietyId] = tex;
    return tex;
}

static char buf1[256] = "", buf2[256] = "", buf3[256] = "", buf4[256] = "", buf5[256] = "", buf6[256] = "";
static char buf7[256] = "", buf8[256] = "", buf9[256] = "";
static char bufCountry[256] = "";
static char orderClient[256] = "", orderPhone[256] = "";
static char errorMsg[512] = "";
static int intVal = 0;
static int orderPlantId = 0;
static int orderIdVal = 0;
static int selectedPlantId = -1;
static int locationIdVal = 0;
static int varietyTypeIdx = 0;
static int varietyLocIdx = 0;
static int lightIdx = 1;
static float priceVal = 0.0f;
static float heightVal = 2.5f;
static int bloomIdx = 0;
static float crownVal = 1.2f;
static int growthIdx = 0;
static int editVarietyId = -1;
static char editName[256] = "";
static char editColor[256] = "";
static int editAdapt = 0;
static int editLightIdx = 1;
static int editLocIdx = 0;
static float editPrice = 0.0f;
static float editHeight = 0.0f;
static int editBloomIdx = 0;
static float editCrown = 0.0f;
static int editGrowthIdx = 0;
static int arrivalSupplierIdx = 0;
static int arrivalLocationIdx = -1;
static int arrivalQty = 1;
static float arrivalCost = 0.0f;
static float supplierQualityPct = 90.0f;
static float supplierPriceFactor = 1.0f;
static float locationQualityPct = 100.0f;
static int arrivalVarietyId = -1;
static int selectedVarietyId = -1;
static int orderQty = 1;
static bool showPlantDetail = false;
static bool showVarietyDetail = false;
static bool isLoggedIn = false;
static bool isAdmin = false;
static char loginBuf[256] = "";
static char passwordBuf[256] = "";
static std::vector<int> cartPlantIds;
static std::vector<int> buyerCart;
static int currentTab = 0;
static ImFont* playfairFont = nullptr;
static ImFont* playfairLarge = nullptr;
static ImFont* interRegular = nullptr;
static ImFont* interSemiBold = nullptr;
static ImFont* interBold = nullptr;
static ImFont* interHeader = nullptr;

static void ShowError(const char* msg) {
    snprintf(errorMsg, sizeof(errorMsg), "%s", msg);
}

static void DrawError() {
    if (errorMsg[0] == '\0') return;
    ImGui::OpenPopup("Ошибка");
    if (ImGui::BeginPopupModal("Ошибка", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "%s", errorMsg);
        ImGui::Separator();
        if (ImGui::Button("OK")) {
            errorMsg[0] = '\0';
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

static void DrawLogin() {
    ImGui::SetNextWindowSize(ImVec2(420, 300), ImGuiCond_Always);
    ImGui::Begin("Вход", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);
    ImGui::Text("Логин");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##login", "Введите логин", loginBuf, sizeof(loginBuf));
    ImGui::Text("Пароль");
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##password", "Введите пароль", passwordBuf, sizeof(passwordBuf), ImGuiInputTextFlags_Password);
    ImGui::Dummy(ImVec2(0, 8));
    float btnW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    if (ImGui::Button("Войти", ImVec2(btnW, 42))) {
        if (std::string(loginBuf) == "admin" && std::string(passwordBuf) == "1234") {
            isAdmin = true;
        } else {
            isAdmin = false;
        }
        isLoggedIn = true;
        currentTab = 0;
    }
    ImGui::SameLine();
    if (ImGui::Button("Регистрация", ImVec2(btnW, 42))) {
        isAdmin = false;
        isLoggedIn = true;
        currentTab = 0;
    }
    ImGui::End();
}

void SeedData() {
    nursery.addVariety("Монстера деликатесная", "кустарник", "зелёный", 14, "средняя", "оранжерея", 120.0, 0.0, "", 1.8, "прямостоячий");
    nursery.addVariety("Фикус лировидный", "дерево", "зелёный", 21, "высокая", "оранжерея", 250.0, 2.5, "", 0.0, "");
    nursery.addVariety("Сансевиерия трёхполосая", "кустарник", "зелёный", 10, "низкая", "теплица", 45.0, 0.0, "", 0.8, "прямостоячий");
    nursery.addVariety("Замиокулькас", "кустарник", "зелёный", 8, "низкая", "теплица", 60.0, 0.0, "", 0.6, "прямостоячий");
    nursery.addVariety("Орхидея двойная крупная", "цветок", "синий", 7, "высокая", "оранжерея", 180.0, 0.0, "весна", 0.0, "");
    nursery.addVariety("Потос мраморная королева", "кустарник", "бело-зелёный", 5, "средняя", "теплица", 35.0, 0.0, "", 1.0, "ампельный");

    nursery.addLocation("Теплица №1", "теплица", 50, "средняя", 0.95);
    nursery.addLocation("Оранжерея", "оранжерея", 100, "высокая", 1.0);
    nursery.addLocation("Теплица №2", "теплица", 40, "низкая", 0.85);

    nursery.addSupplier("Viveros Mediterraneo", "+34-91-555-01-23", "info@viverosmed.es", "деревья", "Испания", 0.90, 1.1);
    nursery.addSupplier("Flora Italia", "+39-06-555-02-34", "sales@floraitalia.it", "цветы", "Италия", 0.80, 0.9);
    nursery.addSupplier("Aegean Plants", "+30-210-555-03-45", "contact@aegeanplants.gr", "кустарники", "Греция", 0.85, 1.0);
    nursery.addSupplier("Jadranske Biljke", "+385-1-555-04-56", "info@jadranskebiljke.hr", "кустарники", "Хорватия", 0.88, 1.05);
    nursery.addSupplier("Pépinières de Provence", "+33-1-55-55-05-67", "contact@pepinieres-provence.fr", "деревья", "Франция", 0.92, 1.15);

    nursery.registerArrival(1, 1, 5, 5000.0);
    nursery.registerArrival(2, 2, 10, 3000.0);
    nursery.registerArrival(3, 3, 8, 4000.0);
    nursery.registerArrival(2, 4, 15, 2000.0);
    nursery.registerArrival(1, 5, 3, 8000.0);
    nursery.registerArrival(3, 6, 6, 2500.0);

    nursery.advanceDays(1);
}

static ImVec4 StatusColor(const std::string& s) {
    if (s == "ГОТОВ К ПРОДАЖЕ" || s == "ГОТОВА К ПРОДАЖЕ" || s == "ЗДОРОВО" || s == "ВЫПОЛНЕН" || s == "ОТГРУЖЕН")
        return ImVec4(0.118f, 0.337f, 0.133f, 1.0f);
    if (s == "АДАПТАЦИЯ" || s == "В АДАПТАЦИИ" || s == "ПРИНЯТА")
        return ImVec4(0.541f, 0.325f, 0.0f, 1.0f);
    if (s == "КАРАНТИН" || s == "БОЛЕЕТ")
        return ImVec4(0.620f, 0.165f, 0.169f, 1.0f);
    if (s == "ЗАРЕЗЕРВИРОВАН" || s == "СОБРАН")
        return ImVec4(0.05f, 0.28f, 0.64f, 1.0f);
    if (s == "ПРОДАНО" || s == "СПИСАН" || s == "РАСПРОДАНА" || s == "ОТМЕНЁН")
        return ImVec4(0.45f, 0.45f, 0.45f, 1.0f);
    return ImVec4(0.08f, 0.21f, 0.10f, 1.0f);
}

static void ColoredText(const std::string& s) {
    ImGui::TextColored(StatusColor(s), "%s", s.c_str());
}

static std::string VarietyName(int id) {
    for (const auto& v : nursery.getVarieties()) if (v.getId() == id) return v.getName();
    return "—";
}
static std::string LocationName(int id) {
    if (id == -1) return "не размещено";
    for (const auto& l : nursery.getLocations()) if (l.getId() == id) return l.getName();
    return "—";
}
static std::string SupplierName(int id) {
    for (const auto& s : nursery.getSuppliers()) if (s.getId() == id) return s.getName();
    return "—";
}
static std::string BatchVarietyName(int batchId) {
    for (const auto& b : nursery.getBatches()) {
        if (b.getId() == batchId) return VarietyName(b.getVarietyId());
    }
    return "—";
}

struct UpcomingEvent {
    std::string date;
    std::string title;
    std::string object;
    int daysLeft;
};

static int DaysBetween(const std::string& from, const std::string& to) {
    if (from.size() < 10 || to.size() < 10) return 0;
    auto toDays = [](const std::string& d) {
        int y = std::stoi(d.substr(0, 4));
        int m = std::stoi(d.substr(5, 2));
        int day = std::stoi(d.substr(8, 2));
        static const int cum[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
        int leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        int days = y * 365 + y / 4 - y / 100 + y / 400 + cum[m - 1] + day;
        if (leap && m > 2) ++days;
        return days;
    };
    return toDays(to) - toDays(from);
}

static std::vector<UpcomingEvent> CollectUpcomingEvents() {
    std::vector<UpcomingEvent> events;
    const std::string& today = nursery.getCurrentDate();

    for (const auto& b : nursery.getBatches()) {
        if (b.getStatus() == "РАСПРОДАНА" || b.getStatus() == "ГОТОВА К ПРОДАЖЕ") continue;
        const Variety* var = nullptr;
        for (const auto& v : nursery.getVarieties()) {
            if (v.getId() == b.getVarietyId()) { var = &v; break; }
        }
        if (!var) continue;
        double minQuality = 1.0;
        for (auto* p : nursery.getPlants()) {
            if (p->getBatchId() != b.getId() || p->getStatus() != "АДАПТАЦИЯ") continue;
            for (const auto& loc : nursery.getLocations()) {
                if (loc.getId() == p->getLocationId()) {
                    if (loc.getQuality() < minQuality) minQuality = loc.getQuality();
                    break;
                }
            }
        }
        int effectiveDays = static_cast<int>(var->getAdaptationDays() / minQuality + 0.5);
        std::string ready = b.readyDate(effectiveDays);
        int left = DaysBetween(today, ready);
        events.push_back({ready, "Партия готова",
                          "Партия " + std::to_string(b.getId()) + " · " + var->getName(),
                          left});
    }

    for (const auto& o : nursery.getOrders()) {
        if (o.getStatus() == "ВЫПОЛНЕН" || o.getStatus() == "ОТМЕНЁН") continue;
        if (o.getDueDate().empty()) continue;
        int left = DaysBetween(today, o.getDueDate());
        bool overdue = o.isOverdue(today);
        events.push_back({o.getDueDate(),
                          overdue ? "Заказ просрочен" : "Срок заказа истекает",
                          "Заказ " + std::to_string(o.getId()) + " · " + o.getClientName(),
                          left});
    }

    for (auto* p : nursery.getPlants()) {
        if (p->getHealth() != "КАРАНТИН") continue;
        events.push_back({today, "Растение в карантине",
                          "Растение " + std::to_string(p->getId()) + " · " + VarietyName(p->getVarietyId()),
                          0});
    }

    for (const auto& l : nursery.getLocations()) {
        if (l.getCapacity() <= 0) continue;
        double frac = (double)l.getOccupied() / (double)l.getCapacity();
        if (frac < 0.9) continue;
        char buf[256];
        snprintf(buf, sizeof(buf), "Место заполнено на %.0f%%: %s (%d/%d)",
                 frac * 100.0, l.getName().c_str(), l.getOccupied(), l.getCapacity());
        events.push_back({today, "Место почти заполнено", buf, 0});
    }

    for (const auto& s : nursery.getSuppliers()) {
        if (s.getTotalPlants() < 10 || s.defectRate() <= 0.2) continue;
        char buf[256];
        snprintf(buf, sizeof(buf), "Поставщик: %s (%.0f%%)",
                 s.getName().c_str(), s.defectRate() * 100.0);
        events.push_back({today, "Высокий брак", buf, 0});
    }

    for (const auto& b : nursery.getBatches()) {
        if (b.getStatus() == "РАСПРОДАНА") continue;
        int remaining = 0;
        for (auto* p : nursery.getPlants()) {
            if (p->getBatchId() == b.getId() && p->getStatus() != "ПРОДАНО" && p->getHealth() != "СПИСАН") ++remaining;
        }
        if (remaining <= 0 || remaining > 2) continue;
        events.push_back({today, "Партия почти распродана",
                          "Партия " + std::to_string(b.getId()) + " · осталось " + std::to_string(remaining),
                          0});
    }

    std::sort(events.begin(), events.end(), [](const UpcomingEvent& a, const UpcomingEvent& b) {
        if (a.date != b.date) return a.date < b.date;
        return a.daysLeft < b.daysLeft;
    });
    return events;
}

static void DrawDashboard() {
    int total = 0, ready = 0, adapting = 0, reserved = 0, quarantine = 0, sold = 0;
    for (auto* p : nursery.getPlants()) {
        if (p->getStatus() == "ПРОДАНО") { ++sold; continue; }
        ++total;
        if (p->getStatus() == "ГОТОВ К ПРОДАЖЕ") ++ready;
        if (p->getStatus() == "АДАПТАЦИЯ") ++adapting;
        if (p->getStatus() == "ЗАРЕЗЕРВИРОВАН") ++reserved;
        if (p->getHealth() == "КАРАНТИН") ++quarantine;
    }

    float availW = ImGui::GetContentRegionAvail().x;
    float sideW = 900.0f;
    float mainW = availW - sideW - ImGui::GetStyle().ItemSpacing.x;
    if (mainW < 300.0f) mainW = 300.0f;

    ImGui::BeginChild("DashboardMain", ImVec2(mainW, 0), false);
    ImGui::Text("Текущая дата: %s", nursery.getCurrentDate().c_str());
    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.10f, 0.10f, 0.10f, 1.0f), "Растений всего: %d", total);
    ImGui::TextColored(ImVec4(0.118f, 0.337f, 0.133f, 1.0f), "Готово к продаже: %d", ready);
    ImGui::TextColored(ImVec4(0.541f, 0.325f, 0.0f, 1.0f), "В адаптации: %d", adapting);
    ImGui::TextColored(ImVec4(0.05f, 0.28f, 0.64f, 1.0f), "Зарезервировано: %d", reserved);
    ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "В карантине: %d", quarantine);
    ImGui::Text("Продано: %d", sold);
    ImGui::Separator();
    ImGui::Text("Сортов: %d | Партий: %d | Мест: %d | Поставщиков: %d | Заказов: %d",
        nursery.getVarieties().getSize(), nursery.getBatches().getSize(),
        nursery.getLocations().getSize(), nursery.getSuppliers().getSize(), nursery.getOrders().getSize());
    ImGui::Separator();
    ImGui::Text("Выручка: %.2f BYN", nursery.totalRevenue());
    ImGui::Text("Закупка: %.2f BYN", nursery.totalPurchaseCost());
    ImGui::TextColored(nursery.totalProfit() >= 0 ? ImVec4(0.09f, 0.37f, 0.13f, 1.0f) : ImVec4(0.61f, 0.11f, 0.11f, 1.0f),
        "Прибыль: %.2f BYN", nursery.totalProfit());
    ImGui::Separator();
    ImGui::Text("Заполненность мест:");
    for (const auto& l : nursery.getLocations()) {
        float frac = l.getCapacity() > 0 ? (float)l.getOccupied() / l.getCapacity() : 0.0f;
        char label[128];
        snprintf(label, sizeof(label), "%s (%d/%d)", l.getName().c_str(), l.getOccupied(), l.getCapacity());
        ImGui::ProgressBar(frac, ImVec2(300, 0), label);
    }
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("DashboardSide", ImVec2(sideW, 0), true);
    ImGui::Text("Календарь");
    ImGui::Separator();
    ImGui::Text("Текущая дата: %s", nursery.getCurrentDate().c_str());
    ImGui::InputInt("Дней", &intVal);
    if (ImGui::Button("+N дней")) {
        try { nursery.advanceDays(intVal); }
        catch (const NurseryException& e) { ShowError(e.what()); }
    }
    ImGui::Separator();
    if (ImGui::Button("Сохранить state.txt")) {
        try { FileManager::saveState(nursery, "state.txt"); FileManager::writeLog("Сохранено состояние"); }
        catch (const NurseryException& e) { ShowError(e.what()); }
    }
    if (ImGui::Button("Загрузить state.txt")) {
        try { FileManager::loadState(nursery, "state.txt"); FileManager::writeLog("Загружено состояние"); }
        catch (const NurseryException& e) { ShowError(e.what()); }
    }
    if (ImGui::Button("Создать report.txt")) {
        try { FileManager::createReport(nursery, "report.txt"); FileManager::writeLog("Создан отчёт"); }
        catch (const NurseryException& e) { ShowError(e.what()); }
    }
    ImGui::Separator();
    ImGui::Text("Предстоящие события");
    auto events = CollectUpcomingEvents();
    if (events.empty()) {
        ImGui::Text("Нет предстоящих событий");
    } else if (ImGui::BeginTable("UpcomingEvents", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 0))) {
        ImGui::TableSetupColumn("Дата", ImGuiTableColumnFlags_WidthFixed, 90.0f);
        ImGui::TableSetupColumn("Событие", ImGuiTableColumnFlags_WidthFixed, 175.0f);
        ImGui::TableSetupColumn("Объект", ImGuiTableColumnFlags_WidthFixed, 445.0f);
        ImGui::TableSetupColumn("Осталось", ImGuiTableColumnFlags_WidthFixed, 100.0f);
        ImGui::TableHeadersRow();
        for (const auto& ev : events) {
            ImGui::TableNextRow();
            bool overdue = ev.daysLeft < 0;
            if (overdue) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.620f, 0.165f, 0.169f, 1.0f));
            ImGui::TableNextColumn(); ImGui::Text("%s", ev.date.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", ev.title.c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", ev.object.c_str());
            ImGui::TableNextColumn();
            if (ev.daysLeft < 0) ImGui::Text("%d дн.", ev.daysLeft);
            else if (ev.daysLeft == 0) ImGui::Text("сегодня");
            else ImGui::Text("%d дн.", ev.daysLeft);
            if (overdue) ImGui::PopStyleColor();
        }
        ImGui::EndTable();
    }
    ImGui::EndChild();
}

static void DrawBuyerCatalog() {
    DrawError();
    auto stocks = nursery.stockByVariety();
    float availW = ImGui::GetContentRegionAvail().x;
    float cardW = 280.0f;
    float spacing = 24.0f;
    int cols = (int)((availW + spacing) / (cardW + spacing));
    if (cols < 1) cols = 1;
    int col = 0;
    for (const auto& s : stocks) {
        const Variety* var = nullptr;
        for (const auto& v : nursery.getVarieties()) if (v.getId() == s.varietyId) { var = &v; break; }
        if (!var) continue;
        if (col > 0) ImGui::SameLine(0, spacing);
        ImGui::BeginGroup();
        GLuint tex = GetVarietyTexture(s.varietyId);
        float cardH = cardW * 1.15f;
        if (tex) {
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
            float targetAspect = cardW / cardH;
            float srcAspect = 1.0f;
            int tw = 0, th = 0;
            glBindTexture(GL_TEXTURE_2D, tex);
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &tw);
            glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &th);
            if (tw > 0 && th > 0) srcAspect = (float)tw / (float)th;
            ImVec2 uv0(0.0f, 0.0f), uv1(1.0f, 1.0f);
            if (srcAspect > targetAspect) {
                float crop = targetAspect / srcAspect;
                float off = (1.0f - crop) * 0.5f;
                uv0.x = off;
                uv1.x = off + crop;
            } else {
                float crop = srcAspect / targetAspect;
                float off = (1.0f - crop) * 0.5f;
                uv0.y = off;
                uv1.y = off + crop;
            }
            if (ImGui::ImageButton(("##card" + std::to_string(s.varietyId)).c_str(), (ImTextureID)tex, ImVec2(cardW, cardH), uv0, uv1)) {
                selectedVarietyId = s.varietyId;
                showVarietyDetail = true;
            }
            ImGui::PopStyleVar();
        } else {
            ImGui::Dummy(ImVec2(cardW, cardH));
            ImGui::Text("[фото]");
        }
        ImGui::PushFont(interSemiBold);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
        ImGui::Text("%s", var->getName().c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::PushFont(interRegular);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.38f, 0.33f, 1.0f));
        ImGui::Text("%s", var->getPlantType().c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::PushFont(interBold);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
        ImGui::Text("%.2f BYN", var->getPrice());
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::SameLine();
        float btnX = ImGui::GetCursorPosX() + (cardW - 110.0f - (ImGui::GetCursorPosX() - ImGui::GetCursorPosX()));
        (void)btnX;
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.702f, 0.820f, 0.686f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.761f, 0.878f, 0.745f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.65f, 0.78f, 0.63f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.21f, 0.10f, 1.0f));
        if (ImGui::Button(("+ В заказ##" + std::to_string(s.varietyId)).c_str(), ImVec2(110, 36))) {
            int added = 0;
            for (auto* p : nursery.getPlants()) {
                if (p->getVarietyId() != s.varietyId) continue;
                if (!p->isSellable(nursery.getCurrentDate())) continue;
                if (std::find(buyerCart.begin(), buyerCart.end(), p->getId()) != buyerCart.end()) continue;
                buyerCart.push_back(p->getId());
                ++added;
                break;
            }
            if (added == 0) ShowError("Нет готовых растений этого сорта");
        }
        ImGui::PopStyleColor(4);
        ImGui::EndGroup();
        ++col;
        if (col >= cols) {
            col = 0;
            ImGui::Dummy(ImVec2(0, 20));
        }
    }
    ImGui::Separator();
    double cartSum = 0.0;
    for (int pid : buyerCart) {
        Plant* p = nursery.findPlant(pid);
        if (p) cartSum += p->getPrice();
    }
    ImGui::Text("Корзина: %d растений, сумма: %.2f BYN", (int)buyerCart.size(), cartSum);
    ImGui::SameLine();
    if (ImGui::Button("Оформить заказ")) ImGui::OpenPopup("Оформление заказа");
    if (ImGui::BeginPopupModal("Оформление заказа", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Ваша корзина:");
        if (ImGui::BeginTable("BuyerCartTable", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("ID");
            ImGui::TableSetupColumn("Сорт");
            ImGui::TableSetupColumn("Цена");
            ImGui::TableSetupColumn("Действие");
            ImGui::TableHeadersRow();
            for (size_t i = 0; i < buyerCart.size(); ) {
                Plant* p = nursery.findPlant(buyerCart[i]);
                if (!p) { buyerCart.erase(buyerCart.begin() + i); continue; }
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%d", p->getId());
                ImGui::TableNextColumn(); ImGui::Text("%s", VarietyName(p->getVarietyId()).c_str());
                ImGui::TableNextColumn(); ImGui::Text("%.2f BYN", p->getPrice());
                ImGui::TableNextColumn();
                if (ImGui::Button(("Убрать##" + std::to_string(p->getId())).c_str())) {
                    buyerCart.erase(buyerCart.begin() + i);
                    continue;
                }
                ++i;
            }
            ImGui::EndTable();
        }
        ImGui::Text("Итого: %.2f BYN", cartSum);
        ImGui::InputText("Имя *", orderClient, sizeof(orderClient));
        ImGui::InputText("Телефон *", orderPhone, sizeof(orderPhone));
        bool phoneOk = isValidPhone(orderPhone);
        if (orderPhone[0] != '\0' && !phoneOk) {
            ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "Неверный формат телефона. Пример: +375-29-123-45-67");
        }
        bool canCreate = orderClient[0] != '\0' && phoneOk && !buyerCart.empty();
        if (!canCreate) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "Имя, телефон и растения обязательны");
        if (ImGui::Button("Подтвердить заказ")) {
            if (!canCreate) { ShowError("Заполните имя, телефон и выберите растения"); }
            else {
                try {
                    std::vector<OrderItem> items;
                    for (int pid : buyerCart) items.push_back({pid, -1, 1, 0.0});
                    nursery.createOrder(orderClient, orderPhone, items);
                    orderClient[0] = orderPhone[0] = '\0';
                    buyerCart.clear();
                    ImGui::CloseCurrentPopup();
                } catch (const NurseryException& e) { ShowError(e.what()); }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

static void DrawPlantsTab() {
    DrawError();
    auto stocks = nursery.stockByVariety();
    if (ImGui::BeginTable("PlantsTable", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ФОТО", ImGuiTableColumnFlags_WidthFixed, 96.0f);
        ImGui::TableSetupColumn("СОРТ");
        ImGui::TableSetupColumn("ВСЕГО");
        ImGui::TableSetupColumn("ГОТОВО");
        ImGui::TableSetupColumn("АДАПТАЦИЯ");
        ImGui::TableSetupColumn("ЗАРЕЗЕРВИРОВАНО");
        ImGui::TableSetupColumn("ПРОДАНО");
        ImGui::TableSetupColumn("ЦЕНА");
        ImGui::PushFont(interHeader);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.42f, 0.46f, 0.35f, 1.0f));
        ImGui::TableHeadersRow();
        ImGui::PopStyleColor();
        ImGui::PopFont();
        for (const auto& s : stocks) {
            std::string vname = VarietyName(s.varietyId);
            double vprice = 0.0;
            for (const auto& v : nursery.getVarieties()) if (v.getId() == s.varietyId) vprice = v.getPrice();
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImVec2 cellMin = ImGui::GetCursorScreenPos();
            GLuint tex = GetVarietyTexture(s.varietyId);
            if (tex) {
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
                if (ImGui::ImageButton(("##img" + std::to_string(s.varietyId)).c_str(), (ImTextureID)tex, ImVec2(80, 80))) {
                    selectedVarietyId = s.varietyId;
                    showVarietyDetail = true;
                }
                ImGui::PopStyleVar();
                ImVec2 imgMin = ImGui::GetItemRectMin();
                ImVec2 imgMax = ImGui::GetItemRectMax();
                ImDrawList* dl = ImGui::GetWindowDrawList();
                dl->AddRectFilled(ImVec2(cellMin.x, imgMin.y), ImVec2(imgMin.x, imgMax.y), IM_COL32(255, 244, 232, 255));
                dl->AddRectFilled(ImVec2(imgMax.x, imgMin.y), ImVec2(cellMin.x + 96.0f, imgMax.y), IM_COL32(255, 244, 232, 255));
                dl->AddRectFilled(ImVec2(cellMin.x, cellMin.y), ImVec2(cellMin.x + 96.0f, imgMin.y), IM_COL32(255, 244, 232, 255));
                dl->AddRectFilled(ImVec2(cellMin.x, imgMax.y), ImVec2(cellMin.x + 96.0f, imgMax.y + 8.0f), IM_COL32(255, 244, 232, 255));
                dl->AddRect(imgMin, imgMax, IM_COL32(179, 209, 175, 255), 6.0f);
            } else {
                ImGui::Text("[фото]");
            }
            ImGui::TableNextColumn();
            if (ImGui::Selectable(("##name" + std::to_string(s.varietyId)).c_str(), selectedVarietyId == s.varietyId, ImGuiSelectableFlags_SpanAllColumns)) {
                selectedVarietyId = s.varietyId;
                showVarietyDetail = true;
            }
            ImGui::SameLine();
            ImGui::PushFont(interSemiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
            ImGui::Text("%s", vname.c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::TableNextColumn(); ImGui::Text("%d", s.total);
            ImGui::TableNextColumn(); ImGui::Text("%d", s.ready);
            ImGui::TableNextColumn(); ImGui::Text("%d", s.adapting);
            ImGui::TableNextColumn(); ImGui::Text("%d", s.reserved);
            ImGui::TableNextColumn(); ImGui::Text("%d", s.sold);
            ImGui::TableNextColumn();
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("%.2f", vprice);
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::SameLine();
            ImGui::PushFont(interRegular);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.52f, 1.0f));
            ImGui::Text("BYN");
            ImGui::PopStyleColor();
            ImGui::PopFont();
        }
        ImGui::EndTable();
    }
    ImGui::Text("Клик по строке — детали сорта");
}

static void DrawVarietiesTab() {
    DrawError();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.44f, 0.83f, 0.46f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.50f, 0.87f, 0.52f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.38f, 0.78f, 0.41f, 1.0f));
    if (ImGui::Button("Добавить сорт")) ImGui::OpenPopup("Добавление сорта");
    ImGui::PopStyleColor(3);
    if (ImGui::BeginTable("VarietiesTable", 9, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40);
        ImGui::TableSetupColumn("НАЗВАНИЕ");
        ImGui::TableSetupColumn("ТИП");
        ImGui::TableSetupColumn("ЦВЕТ");
        ImGui::TableSetupColumn("АДАПТАЦИЯ");
        ImGui::TableSetupColumn("ОСВЕЩЁННОСТЬ");
        ImGui::TableSetupColumn("МЕСТО");
        ImGui::TableSetupColumn("ЦЕНА");
        if (isAdmin) ImGui::TableSetupColumn("Действие", ImGuiTableColumnFlags_WidthFixed, 110);
        ImGui::PushFont(interHeader);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.42f, 0.46f, 0.35f, 1.0f));
        ImGui::TableHeadersRow();
        ImGui::PopStyleColor();
        ImGui::PopFont();
        for (const auto& v : nursery.getVarieties()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%d", v.getId());
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                arrivalVarietyId = v.getId();
            }
            ImGui::TableNextColumn();
            ImGui::PushFont(interSemiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
            ImGui::Text("%s", v.getName().c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                arrivalVarietyId = v.getId();
            }
            ImGui::TableNextColumn(); ImGui::Text("%s", v.getPlantType().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", v.getColor().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%d дн", v.getAdaptationDays());
            ImGui::TableNextColumn(); ImGui::Text("%s", v.getLightRequirement().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", v.getPreferredLocation().c_str());
            ImGui::TableNextColumn();
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("%.2f", v.getPrice());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::SameLine();
            ImGui::PushFont(interRegular);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.52f, 1.0f));
            ImGui::Text("BYN");
            ImGui::PopStyleColor();
            ImGui::PopFont();
            if (isAdmin) {
                ImGui::TableNextColumn();
                if (ImGui::Button(("Изменить##" + std::to_string(v.getId())).c_str())) {
                    editVarietyId = v.getId();
                    strncpy_s(editName, v.getName().c_str(), sizeof(editName) - 1);
                    strncpy_s(editColor, v.getColor().c_str(), sizeof(editColor) - 1);
                    editAdapt = v.getAdaptationDays();
                    editLightIdx = v.getLightRequirement() == "низкая" ? 0 : (v.getLightRequirement() == "высокая" ? 2 : 1);
                    editLocIdx = v.getPreferredLocation() == "оранжерея" ? 1 : (v.getPreferredLocation() == "открытый грунт" ? 2 : 0);
                    editPrice = (float)v.getPrice();
                    editHeight = (float)v.getHeightM();
                    editBloomIdx = v.getBloomPeriod() == "лето" ? 1 : (v.getBloomPeriod() == "осень" ? 2 : (v.getBloomPeriod() == "зима" ? 3 : 0));
                    editCrown = (float)v.getCrownDiameter();
                    editGrowthIdx = v.getGrowthForm() == "ампельный" ? 1 : (v.getGrowthForm() == "ползучий" ? 2 : 0);
                }
            }
        }
        ImGui::EndTable();
    }
    ImGui::Text("Двойной клик по строке — зарегистрировать поставку");
    if (arrivalVarietyId != -1 && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        ImGui::OpenPopup("Регистрация поставки");
    }
    if (editVarietyId != -1) {
        ImGui::OpenPopup("Редактирование сорта");
    }
    if (ImGui::BeginPopupModal("Добавление сорта", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const char* types[] = { "цветок", "кустарник", "дерево" };
        const char* lightLevels[] = { "низкая", "средняя", "высокая" };
        const char* locTypes[] = { "теплица", "оранжерея", "открытый грунт" };
        const char* bloomPeriods[] = { "весна", "лето", "осень", "зима" };
        const char* growthForms[] = { "прямостоячий", "ампельный", "ползучий" };
        auto label = [](const char* text) {
            ImGui::Text("%s", text);
            ImGui::SameLine();
            ImGui::SetCursorPosX(170.0f);
        };
        label("Название");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::InputText("##name", buf1, sizeof(buf1));
        label("Тип");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::Combo("##type", &varietyTypeIdx, types, 3);
        label("Цвет");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::InputText("##color", buf3, sizeof(buf3));
        label("Адаптация (дн)");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::InputInt("##adapt", &intVal);
        label("Освещённость");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::Combo("##light", &lightIdx, lightLevels, 3);
        label("Тип места");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::Combo("##loc", &varietyLocIdx, locTypes, 3);
        label("Цена (BYN)");
        ImGui::SetNextItemWidth(320.0f);
        ImGui::InputFloat("##price", &priceVal);
        if (varietyTypeIdx == 2) {
            label("Высота дерева (м) [0.3-5.0]");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputFloat("##height", &heightVal);
        } else if (varietyTypeIdx == 0) {
            label("Период цветения");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::Combo("##bloom", &bloomIdx, bloomPeriods, 4);
        } else if (varietyTypeIdx == 1) {
            label("Диаметр кроны (м) [0.2-3.0]");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputFloat("##crown", &crownVal);
            label("Форма роста");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::Combo("##growth", &growthIdx, growthForms, 3);
        }
        ImGui::Separator();
        if (ImGui::Button("Выбрать фото...")) {
            PickImageFile(varietyImageBuf, sizeof(varietyImageBuf));
        }
        ImGui::SameLine();
        ImGui::TextWrapped("%s", varietyImageBuf[0] != '\0' ? varietyImageBuf : "фото не выбрано");
        ImGui::Separator();
        if (ImGui::Button("Добавить")) {
            try {
                nursery.addVariety(buf1, types[varietyTypeIdx], buf3, intVal, lightLevels[lightIdx], locTypes[varietyLocIdx], priceVal,
                                   heightVal, bloomPeriods[bloomIdx], crownVal, growthForms[growthIdx]);
                int newId = 0;
                for (const auto& v : nursery.getVarieties()) {
                    if (v.getId() > newId) newId = v.getId();
                }
                if (varietyImageBuf[0] != '\0') {
                    varietyImagePaths[newId] = varietyImageBuf;
                    GLuint tex = LoadTexture(varietyImageBuf);
                    if (tex != 0) varietyTextures[newId] = tex;
                    varietyImageBuf[0] = '\0';
                }
                buf1[0] = buf3[0] = '\0';
                ImGui::CloseCurrentPopup();
            } catch (const NurseryException& e) { ShowError(e.what()); }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Редактирование сорта", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        const Variety* editVar = nullptr;
        for (const auto& v : nursery.getVarieties()) if (v.getId() == editVarietyId) { editVar = &v; break; }
        if (!editVar) {
            ImGui::Text("Сорт не найден");
            if (ImGui::Button("Закрыть")) { editVarietyId = -1; ImGui::CloseCurrentPopup(); }
        } else {
            const char* lightLevels[] = { "низкая", "средняя", "высокая" };
            const char* locTypes[] = { "теплица", "оранжерея", "открытый грунт" };
            const char* bloomPeriods[] = { "весна", "лето", "осень", "зима" };
            const char* growthForms[] = { "прямостоячий", "ампельный", "ползучий" };
            auto label = [](const char* text) {
                ImGui::Text("%s", text);
                ImGui::SameLine();
                ImGui::SetCursorPosX(170.0f);
            };
            ImGui::Text("Тип: %s (не изменяется)", editVar->getPlantType().c_str());
            label("Название");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputText("##editName", editName, sizeof(editName));
            label("Цвет");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputText("##editColor", editColor, sizeof(editColor));
            label("Адаптация (дн)");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputInt("##editAdapt", &editAdapt);
            label("Освещённость");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::Combo("##editLight", &editLightIdx, lightLevels, 3);
            label("Тип места");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::Combo("##editLoc", &editLocIdx, locTypes, 3);
            label("Цена (BYN)");
            ImGui::SetNextItemWidth(320.0f);
            ImGui::InputFloat("##editPrice", &editPrice);
            if (editVar->getPlantType() == "дерево") {
                label("Высота дерева (м) [0.3-5.0]");
                ImGui::SetNextItemWidth(320.0f);
                ImGui::InputFloat("##editHeight", &editHeight);
            } else if (editVar->getPlantType() == "цветок") {
                label("Период цветения");
                ImGui::SetNextItemWidth(320.0f);
                ImGui::Combo("##editBloom", &editBloomIdx, bloomPeriods, 4);
            } else if (editVar->getPlantType() == "кустарник") {
                label("Диаметр кроны (м) [0.2-3.0]");
                ImGui::SetNextItemWidth(320.0f);
                ImGui::InputFloat("##editCrown", &editCrown);
                label("Форма роста");
                ImGui::SetNextItemWidth(320.0f);
                ImGui::Combo("##editGrowth", &editGrowthIdx, growthForms, 3);
            }
            ImGui::Separator();
            if (ImGui::Button("Сохранить")) {
                try {
                    nursery.updateVariety(editVarietyId, editName, editColor, editAdapt,
                                          lightLevels[editLightIdx], locTypes[editLocIdx], editPrice,
                                          editHeight, bloomPeriods[editBloomIdx], editCrown, growthForms[editGrowthIdx]);
                    editVarietyId = -1;
                    ImGui::CloseCurrentPopup();
                } catch (const NurseryException& e) { ShowError(e.what()); }
            }
            ImGui::SameLine();
            if (ImGui::Button("Отмена")) { editVarietyId = -1; ImGui::CloseCurrentPopup(); }
        }
        ImGui::EndPopup();
    }
    if (ImGui::BeginPopupModal("Регистрация поставки", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Сорт ID: %d", arrivalVarietyId);
        // Выбор поставщика из списка
        const char* supNames[64];
        int supCount = 0;
        for (const auto& s : nursery.getSuppliers()) {
            if (supCount < 64) supNames[supCount++] = s.getName().c_str();
        }
        if (supCount > 0) {
            if (arrivalSupplierIdx >= supCount) arrivalSupplierIdx = 0;
            ImGui::Combo("Поставщик", &arrivalSupplierIdx, supNames, supCount);
        }
        ImGui::InputInt("Количество", &arrivalQty);
                // Выбор места: авто или конкретное
        const char* locNames[64];
        int locCount = 0;
        locNames[locCount++] = "Авто (по типу сорта)";
        for (const auto& l : nursery.getLocations()) {
            if (locCount < 64) locNames[locCount++] = l.getName().c_str();
        }
        if (arrivalLocationIdx >= locCount) arrivalLocationIdx = 0;
        ImGui::Combo("Место", &arrivalLocationIdx, locNames, locCount);
        
        ImGui::InputFloat("Закупочная цена (BYN)", &arrivalCost);
        {
            double factor = 1.0;
            int idx = 0;
            for (const auto& s : nursery.getSuppliers()) {
                if (idx == arrivalSupplierIdx) { factor = s.getPriceFactor(); break; }
                ++idx;
            }
            ImGui::Text("С учетом наценки: %.2f BYN", arrivalCost * factor);
        }

        if (ImGui::Button("Зарегистрировать")) {
            try {
                int supId = -1;
                int idx = 0;
                for (const auto& s : nursery.getSuppliers()) {
                    if (idx == arrivalSupplierIdx) { supId = s.getId(); break; }
                    ++idx;
                }
                int locId = -1;
                if (arrivalLocationIdx > 0) {
                    int lidx = 0;
                    for (const auto& l : nursery.getLocations()) {
                        if (lidx == arrivalLocationIdx - 1) { locId = l.getId(); break; }
                        ++lidx;
                    }
                }
                nursery.registerArrival(supId, arrivalVarietyId, arrivalQty, arrivalCost, locId);
                ImGui::CloseCurrentPopup();
            } catch (const NurseryException& e) { ShowError(e.what()); }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

static void DrawBatchesTab() {
    if (ImGui::BeginTable("BatchesTable", 10, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("ПОСТАВЩИК");
        ImGui::TableSetupColumn("РАСТЕНИЕ");
        ImGui::TableSetupColumn("ПРИБЫТИЕ");
        ImGui::TableSetupColumn("КОЛ-ВО", ImGuiTableColumnFlags_WidthFixed, 55.0f);
        ImGui::TableSetupColumn("БРАК", ImGuiTableColumnFlags_WidthFixed, 55.0f);
        ImGui::TableSetupColumn("ЗАКУПКА", ImGuiTableColumnFlags_WidthFixed, 85.0f);
        ImGui::TableSetupColumn("ВЫРУЧКА", ImGuiTableColumnFlags_WidthFixed, 85.0f);
        ImGui::TableSetupColumn("ПРИБЫЛЬ", ImGuiTableColumnFlags_WidthFixed, 85.0f);
        ImGui::TableSetupColumn("СТАТУС");
        ImGui::PushFont(interHeader);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.42f, 0.46f, 0.35f, 1.0f));
        ImGui::TableHeadersRow();
        ImGui::PopStyleColor();
        ImGui::PopFont();
        for (const auto& b : nursery.getBatches()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", b.getId());
            ImGui::TableNextColumn();
            ImGui::PushFont(interSemiBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
            ImGui::Text("%s", SupplierName(b.getSupplierId()).c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::TableNextColumn(); ImGui::Text("%s", BatchVarietyName(b.getId()).c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", b.getArrivalDate().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%d", b.getQuantity());
            ImGui::TableNextColumn(); ImGui::Text("%d", b.getDefectiveCount());
            ImGui::TableNextColumn();
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("%.2f", b.getPurchaseCost());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::TableNextColumn();
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("%.2f", b.getRevenue());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::TableNextColumn();
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, b.getProfit() >= 0 ? ImVec4(0.118f, 0.337f, 0.133f, 1.0f) : ImVec4(0.620f, 0.165f, 0.169f, 1.0f));
            ImGui::Text("%.2f", b.getProfit());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::TableNextColumn(); ColoredText(b.getStatus());
        }
        ImGui::EndTable();
    }
}

static void DrawLocationsTab() {
    DrawError();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.44f, 0.83f, 0.46f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.50f, 0.87f, 0.52f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.38f, 0.78f, 0.41f, 1.0f));
    if (ImGui::Button("Добавить место")) ImGui::OpenPopup("Добавление места");
    ImGui::PopStyleColor(3);
    if (ImGui::BeginTable("LocationsTable", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("Название");
        ImGui::TableSetupColumn("Тип");
        ImGui::TableSetupColumn("Заполнено");
        ImGui::TableSetupColumn("Освещённость");
        ImGui::TableSetupColumn("Качество");
        ImGui::TableSetupColumn("Действие");
        ImGui::TableHeadersRow();
        for (const auto& l : nursery.getLocations()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", l.getId());
            ImGui::TableNextColumn(); ImGui::Text("%s", l.getName().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", l.getType().c_str());
            ImGui::TableNextColumn();
            float frac = l.getCapacity() > 0 ? (float)l.getOccupied() / l.getCapacity() : 0.0f;
            char label[64];
            snprintf(label, sizeof(label), "%d/%d", l.getOccupied(), l.getCapacity());
            ImGui::ProgressBar(frac, ImVec2(150, 0), label);
            ImGui::TableNextColumn(); ImGui::Text("%s", l.getLightLevel().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%.0f%%", l.getQuality() * 100.0);
            ImGui::TableNextColumn();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.44f, 0.83f, 0.46f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.50f, 0.87f, 0.52f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.38f, 0.78f, 0.41f, 1.0f));
            if (ImGui::Button(("Удалить##" + std::to_string(l.getId())).c_str())) {
                try { nursery.removeLocation(l.getId()); }
                catch (const NurseryException& e) { ShowError(e.what()); }
            }
            ImGui::PopStyleColor(3);
        }
        ImGui::EndTable();
    }
    if (ImGui::BeginPopupModal("Добавление места", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Название", buf4, sizeof(buf4));
        ImGui::InputText("Тип", buf5, sizeof(buf5));
        ImGui::InputInt("Вместимость", &intVal);
        const char* locLight[] = { "низкая", "средняя", "высокая" };
        ImGui::Combo("Освещённость", &lightIdx, locLight, 3);
        ImGui::InputFloat("Качество (%)", &locationQualityPct);
        if (ImGui::Button("Добавить")) {
            try {
                nursery.addLocation(buf4, buf5, intVal, locLight[lightIdx], locationQualityPct / 100.0f);
                buf4[0] = buf5[0] = '\0';
                ImGui::CloseCurrentPopup();
            } catch (const NurseryException& e) { ShowError(e.what()); }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

static void DrawSuppliersTab() {
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.44f, 0.83f, 0.46f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.50f, 0.87f, 0.52f, 1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.38f, 0.78f, 0.41f, 1.0f));
    if (ImGui::Button("Добавить поставщика")) ImGui::OpenPopup("Добавление поставщика");
    ImGui::PopStyleColor(3);
    if (ImGui::BeginTable("SuppliersTable", 8, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40.0f);
        ImGui::TableSetupColumn("Название");
        ImGui::TableSetupColumn("Страна");
        ImGui::TableSetupColumn("Телефон");
        ImGui::TableSetupColumn("Email");
        ImGui::TableSetupColumn("Специализация");
        ImGui::TableSetupColumn("Качество");
        ImGui::TableSetupColumn("Наценка");
        ImGui::TableHeadersRow();
        for (const auto& s : nursery.getSuppliers()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", s.getId());
            ImGui::TableNextColumn(); ImGui::Text("%s", s.getName().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", s.getCountry().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", s.getPhone().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", s.getEmail().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", s.getSpecialization().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%.0f%%", s.getQuality() * 100.0);
            ImGui::TableNextColumn(); ImGui::Text("%.2f", s.getPriceFactor());
        }
        ImGui::EndTable();
    }
    if (ImGui::BeginPopupModal("Добавление поставщика", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Название", buf6, sizeof(buf6));
        ImGui::InputText("Телефон", buf7, sizeof(buf7));
        if (buf7[0] != '\0' && !isValidPhone(buf7)) {
            ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "Неверный формат телефона. Пример: +34-91-555-01-23");
        }
        ImGui::InputText("Email", buf8, sizeof(buf8));
        ImGui::InputText("Специализация", buf9, sizeof(buf9));
        ImGui::InputText("Страна", bufCountry, sizeof(bufCountry));
        ImGui::InputFloat("Качество (%)", &supplierQualityPct);
        ImGui::InputFloat("Наценка (0.8-1.5)", &supplierPriceFactor);
        if (ImGui::Button("Добавить")) {
            try {
                nursery.addSupplier(buf6, buf7, buf8, buf9, bufCountry, supplierQualityPct / 100.0f, supplierPriceFactor);
                buf6[0] = buf7[0] = buf8[0] = buf9[0] = bufCountry[0] = '\0';
                ImGui::CloseCurrentPopup();
            } catch (const NurseryException& e) { ShowError(e.what()); }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}

static void DrawOrdersTab() {
    DrawError();
    if (!isAdmin) {
        if (ImGui::Button("Создать заказ")) { cartPlantIds.clear(); ImGui::OpenPopup("Создание заказа"); }
    }
    int cols = isAdmin ? 7 : 6;
    if (ImGui::BeginTable("OrdersTable", cols, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("Клиент");
        ImGui::TableSetupColumn("Дата");
        ImGui::TableSetupColumn("Срок");
        ImGui::TableSetupColumn("Статус");
        ImGui::TableSetupColumn("Сумма");
        if (isAdmin) ImGui::TableSetupColumn("Действие");
        ImGui::TableHeadersRow();
        for (const auto& o : nursery.getOrders()) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn(); ImGui::Text("%d", o.getId());
            ImGui::TableNextColumn(); ImGui::Text("%s", o.getClientName().c_str());
            ImGui::TableNextColumn(); ImGui::Text("%s", o.getDate().c_str());
            ImGui::TableNextColumn();
            if (o.isOverdue(nursery.getCurrentDate()))
                ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%s (!)", o.getDueDate().c_str());
            else
                ImGui::Text("%s", o.getDueDate().c_str());
            ImGui::TableNextColumn(); ColoredText(o.getStatus());
            ImGui::TableNextColumn(); ImGui::Text("%.2f BYN", o.getTotal());
            if (isAdmin) {
                ImGui::TableNextColumn();
                if (o.getStatus() != "ВЫПОЛНЕН" && o.getStatus() != "ОТМЕНЁН") {
                    if (ImGui::Button(("Продвинуть##" + std::to_string(o.getId())).c_str())) {
                        try { nursery.advanceOrder(o.getId()); }
                        catch (const NurseryException& e) { ShowError(e.what()); }
                    }
                }
            }
        }
        ImGui::EndTable();
    }
    if (ImGui::BeginPopupModal("Создание заказа", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::InputText("Имя клиента *", orderClient, sizeof(orderClient));
        ImGui::InputText("Телефон *", orderPhone, sizeof(orderPhone));
        ImGui::Separator();
        ImGui::Text("Готовые растения (клик — добавить в заказ):");
        if (ImGui::BeginTable("ReadyPlants", 4, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY, ImVec2(0, 200))) {
            ImGui::TableSetupColumn("ID");
            ImGui::TableSetupColumn("Сорт");
            ImGui::TableSetupColumn("Цена");
            ImGui::TableSetupColumn("В заказе");
            ImGui::TableHeadersRow();
            for (auto* p : nursery.getPlants()) {
                if (p->getStatus() != "ГОТОВ К ПРОДАЖЕ" || p->getHealth() != "ЗДОРОВО") continue;
                bool inCart = std::find(cartPlantIds.begin(), cartPlantIds.end(), p->getId()) != cartPlantIds.end();
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                if (ImGui::Selectable(("##p" + std::to_string(p->getId())).c_str(), inCart, ImGuiSelectableFlags_SpanAllColumns)) {
                    if (inCart) cartPlantIds.erase(std::remove(cartPlantIds.begin(), cartPlantIds.end(), p->getId()), cartPlantIds.end());
                    else cartPlantIds.push_back(p->getId());
                }
                ImGui::SameLine();
                ImGui::Text("%d", p->getId());
                ImGui::TableNextColumn(); ImGui::Text("%s", VarietyName(p->getVarietyId()).c_str());
                ImGui::TableNextColumn(); ImGui::Text("%.2f BYN", p->getPrice());
                ImGui::TableNextColumn(); ImGui::Text(inCart ? "Да" : "—");
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        double cartTotal = 0.0;
        for (int pid : cartPlantIds) {
            Plant* p = nursery.findPlant(pid);
            if (p) cartTotal += p->getPrice();
        }
        ImGui::Text("Выбрано: %d растений, сумма: %.2f BYN", (int)cartPlantIds.size(), cartTotal);
        bool phoneOk = isValidPhone(orderPhone);
        if (orderPhone[0] != '\0' && !phoneOk) {
            ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "Неверный формат телефона. Пример: +375-29-123-45-67");
        }
        bool canCreate = orderClient[0] != '\0' && phoneOk && !cartPlantIds.empty();
        if (!canCreate) ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "Имя, телефон и хотя бы одно растение обязательны");
        if (ImGui::Button("Создать")) {
            if (!canCreate) { ShowError("Заполните имя, телефон и выберите растения"); }
            else {
                try {
                    std::vector<OrderItem> items;
                    for (int pid : cartPlantIds) items.push_back({pid, -1, 1, 0.0});
                    nursery.createOrder(orderClient, orderPhone, items);
                    orderClient[0] = orderPhone[0] = '\0';
                    cartPlantIds.clear();
                    ImGui::CloseCurrentPopup();
                } catch (const NurseryException& e) { ShowError(e.what()); }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Отмена")) { cartPlantIds.clear(); ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}

static void DrawPlantDetail() {
    if (!showPlantDetail) return;
    Plant* p = nursery.findPlant(selectedPlantId);
    if (!p) { showPlantDetail = false; return; }
    ImGui::OpenPopup("Описание растения");
    if (ImGui::BeginPopupModal("Описание растения", &showPlantDetail, ImGuiWindowFlags_AlwaysAutoResize)) {
        const Variety* var = nullptr;
        for (const auto& v : nursery.getVarieties()) if (v.getId() == p->getVarietyId()) { var = &v; break; }
        const GrowingLocation* loc = nullptr;
        for (const auto& l : nursery.getLocations()) if (l.getId() == p->getLocationId()) { loc = &l; break; }
        ImGui::Text("Растение ID: %d", p->getId());
        ImGui::Text("Тип: %s", p->getType().c_str());
        ImGui::Text("Сорт: %s", VarietyName(p->getVarietyId()).c_str());
        if (var) {
            ImGui::Text("Цвет сорта: %s", var->getColor().c_str());
            ImGui::Text("Адаптация сорта: %d дн", var->getAdaptationDays());
            ImGui::Text("Требуемая освещённость: %s", var->getLightRequirement().c_str());
            ImGui::Text("Предпочитаемое место: %s", var->getPreferredLocation().c_str());
        }
        ImGui::Text("Партия: %d", p->getBatchId());
        ImGui::Text("Место: %s", LocationName(p->getLocationId()).c_str());
        if (loc) {
            ImGui::Text("Тип места: %s", loc->getType().c_str());
            ImGui::Text("Освещённость места: %s", loc->getLightLevel().c_str());
            ImGui::Text("Качество места: %.0f%%", loc->getQuality() * 100.0);
            ImGui::Text("Свет подходит: %s", var && loc->fitsLight(var->getLightRequirement()) ? "да" : "нет");
        }
        ImGui::Text("Цена: %.2f BYN", p->getPrice());
        ImGui::Text("Возраст: %d мес", p->getAgeMonths());
        ImGui::Text("Здоровье: "); ImGui::SameLine(); ColoredText(p->getHealth());
        ImGui::Text("Статус: "); ImGui::SameLine(); ColoredText(p->getStatus());
        ImGui::Text("Занимаемое место: %.1f", p->requiredSpace());
        if (auto* t = dynamic_cast<Tree*>(p)) {
            ImGui::Text("Высота: %.1f м", t->getHeightM());
            ImGui::Text("Освещённость: %s", t->getLightRequirement().c_str());
        } else if (auto* f = dynamic_cast<Flower*>(p)) {
            ImGui::Text("Период цветения: %s", f->getBloomPeriod().c_str());
            ImGui::Text("Цвет цветения: %s", f->getBloomColor().c_str());
            ImGui::Text("Цветёт сейчас: %s", f->isBlooming(nursery.getCurrentDate()) ? "да" : "нет");
        } else if (auto* s = dynamic_cast<Shrub*>(p)) {
            ImGui::Text("Диаметр кроны: %.1f м", s->getCrownDiameter());
            ImGui::Text("Форма роста: %s", s->getGrowthForm().c_str());
            ImGui::Text("Нужна обрезка: %s", s->needsPruning() ? "да" : "нет");
        }
        if (p->needsAttention(nursery.getCurrentDate())) {
            ImGui::TextColored(ImVec4(0.62f, 0.16f, 0.17f, 1.0f), "Требует внимания");
        }
        ImGui::Separator();
        ImGui::TextWrapped("%s", p->careInstructions().c_str());
        ImGui::Separator();
        if (isAdmin && p->getHealth() != "СПИСАН") {
            if (p->getHealth() != "КАРАНТИН") {
                if (ImGui::Button("В карантин")) {
                    try { p->quarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                }
            } else {
                if (ImGui::Button("Снять с карантина")) {
                    try { p->releaseFromQuarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                }
            }
            ImGui::SameLine();
        }
        if (ImGui::Button("Закрыть")) { showPlantDetail = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}

static void DrawVarietyDetail() {
    if (!showVarietyDetail) return;
    const Variety* var = nullptr;
    for (const auto& v : nursery.getVarieties()) if (v.getId() == selectedVarietyId) { var = &v; break; }
    if (!var) { showVarietyDetail = false; return; }
    ImGui::OpenPopup("Сорт");
    if (!isAdmin) {
        ImGui::SetNextWindowSize(ImVec2(1100, 700), ImGuiCond_Always);
        if (ImGui::BeginPopupModal("Сорт", &showVarietyDetail, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
            GLuint tex = GetVarietyTexture(selectedVarietyId);
            if (tex) ImGui::Image((ImTextureID)tex, ImVec2(520, 620));
            else ImGui::Text("[большая картинка]");
            ImGui::SameLine();
            ImGui::BeginGroup();
            ImGui::PushFont(playfairLarge);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
            ImGui::TextWrapped("%s", var->getName().c_str());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::Text("%s (%s)", var->getPlantType().c_str(), var->getColor().c_str());
            ImGui::PushFont(interBold);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("%.2f BYN", var->getPrice());
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::Separator();
            ImGui::Text("Инструкция по уходу:");
            Plant* sample = nullptr;
            for (auto* p : nursery.getPlants()) if (p->getVarietyId() == selectedVarietyId) { sample = p; break; }
            if (sample) ImGui::TextWrapped("%s", sample->careInstructions().c_str());
            else ImGui::Text("Общий уход: полив по мере высыхания почвы.");
            ImGui::Separator();
            int readyCount = 0;
            for (auto* p : nursery.getPlants()) {
                if (p->getVarietyId() == selectedVarietyId && p->isSellable(nursery.getCurrentDate())) ++readyCount;
            }
            ImGui::Text("Доступно к заказу: %d", readyCount);
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.42f, 0.19f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.31f, 0.13f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.97f, 0.95f, 1.0f));
            if (ImGui::Button("Добавить в корзину", ImVec2(220, 44))) {
                int added = 0;
                for (auto* p : nursery.getPlants()) {
                    if (p->getVarietyId() != selectedVarietyId) continue;
                    if (!p->isSellable(nursery.getCurrentDate())) continue;
                    if (std::find(buyerCart.begin(), buyerCart.end(), p->getId()) != buyerCart.end()) continue;
                    buyerCart.push_back(p->getId());
                    ++added;
                    break;
                }
                if (added == 0) ShowError("Нет готовых растений этого сорта");
            }
            ImGui::PopStyleColor(4);
            ImGui::SameLine();
            if (ImGui::Button("Закрыть", ImVec2(120, 44))) { showVarietyDetail = false; ImGui::CloseCurrentPopup(); }
            ImGui::EndGroup();
            ImGui::EndPopup();
        }
        return;
    }
    ImGui::SetNextWindowSize(ImVec2(900, 700), ImGuiCond_Always);
    if (ImGui::BeginPopupModal("Сорт", &showVarietyDetail, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
        GLuint tex = GetVarietyTexture(selectedVarietyId);
        if (tex) ImGui::Image((ImTextureID)tex, ImVec2(160, 160));
        else ImGui::Text("[большая картинка]");
        ImGui::SameLine();
        ImGui::BeginGroup();
        ImGui::Text("Сорт: %s", var->getName().c_str());
        ImGui::Text("Тип: %s | Цвет: %s", var->getPlantType().c_str(), var->getColor().c_str());
        ImGui::Text("Цена: %.2f BYN", var->getPrice());
        auto stocks = nursery.stockByVariety();
        for (const auto& s : stocks) {
            if (s.varietyId != selectedVarietyId) continue;
            ImGui::Text("Всего: %d | Готово: %d", s.total, s.ready);
            ImGui::Text("Адаптация: %d | Зарезервировано: %d", s.adapting, s.reserved);
            ImGui::Text("Продано: %d", s.sold);
        }
        ImGui::EndGroup();
        ImGui::Separator();
        ImGui::Text("Экземпляры:");
        if (ImGui::BeginTable("VarietyPlants", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_NoHostExtendX, ImVec2(0, 380))) {
            ImGui::TableSetupColumn("ID", ImGuiTableColumnFlags_WidthFixed, 40);
            ImGui::TableSetupColumn("Место", ImGuiTableColumnFlags_WidthFixed, 150);
            ImGui::TableSetupColumn("Здоровье", ImGuiTableColumnFlags_WidthFixed, 130);
            ImGui::TableSetupColumn("Статус", ImGuiTableColumnFlags_WidthFixed, 180);
            ImGui::TableSetupColumn("Действия", ImGuiTableColumnFlags_WidthFixed, 280);
            ImGui::TableHeadersRow();
            for (auto* p : nursery.getPlants()) {
                if (p->getVarietyId() != selectedVarietyId) continue;
                ImGui::TableNextRow();
                ImGui::TableNextColumn(); ImGui::Text("%d", p->getId());
                ImGui::TableNextColumn(); ImGui::Text("%s", LocationName(p->getLocationId()).c_str());
                ImGui::TableNextColumn();
                if (p->getStatus() == "ПРОДАНО") ImGui::Text("—");
                else ColoredText(p->getHealth());
                ImGui::TableNextColumn(); ColoredText(p->getStatus());
                ImGui::TableNextColumn();
                if (isAdmin) {
                    if (p->getHealth() != "КАРАНТИН" && p->getStatus() != "ПРОДАНО" && p->getHealth() != "СПИСАН") {
                        if (ImGui::Button(("В карантин##" + std::to_string(p->getId())).c_str())) {
                            try { p->quarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                        }
                    } else if (p->getHealth() == "КАРАНТИН") {
                        if (ImGui::Button(("Снять##" + std::to_string(p->getId())).c_str())) {
                            try { p->releaseFromQuarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                        }
                    }
                    ImGui::SameLine();
                    if (p->getStatus() != "ПРОДАНО" && p->getHealth() != "СПИСАН") {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.961f, 0.839f, 0.839f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.941f, 0.800f, 0.800f, 1.0f));
                        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.922f, 0.761f, 0.761f, 1.0f));
                        if (ImGui::Button(("Списать##" + std::to_string(p->getId())).c_str())) {
                            try { nursery.writeOff(p->getId()); } catch (const NurseryException& e) { ShowError(e.what()); }
                        }
                        ImGui::PopStyleColor(3);
                    }
                }
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        if (ImGui::Button("Закрыть")) { showVarietyDetail = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW), CS_CLASSDC, WndProc, 0L, 0L,
        hInstance, nullptr, nullptr, nullptr, nullptr, L"Nursery", nullptr };
    RegisterClassExW(&wc);
    HWND hWnd = CreateWindowExW(0, wc.lpszClassName, L"Питомник растений",
        WS_OVERLAPPEDWINDOW, 100, 100, 1280, 720,
        nullptr, nullptr, wc.hInstance, nullptr);

    HDC hDC = GetDC(hWnd);
    PIXELFORMATDESCRIPTOR pfd = {};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;
    int pf = ChoosePixelFormat(hDC, &pfd);
    SetPixelFormat(hDC, pf, &pfd);
    HGLRC hRC = wglCreateContext(hDC);
    wglMakeCurrent(hDC, hRC);

    PFNWGLSWAPINTERVALEXTPROC wglSwapIntervalEXT = (PFNWGLSWAPINTERVALEXTPROC)wglGetProcAddress("wglSwapIntervalEXT");
if (wglSwapIntervalEXT) {
    wglSwapIntervalEXT(1);
}

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    interRegular = io.Fonts->AddFontFromFileTTF("assets/Inter-Regular.otf", 20.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    interSemiBold = io.Fonts->AddFontFromFileTTF("assets/Inter-SemiBold.otf", 20.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    interBold = io.Fonts->AddFontFromFileTTF("assets/Inter-Bold.otf", 20.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    interHeader = io.Fonts->AddFontFromFileTTF("assets/Inter-SemiBold.otf", 16.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    playfairFont = io.Fonts->AddFontFromFileTTF("assets/PlayfairDisplay-SemiBold.ttf", 24.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    playfairLarge = io.Fonts->AddFontFromFileTTF("assets/PlayfairDisplay-SemiBold.ttf", 48.0f, nullptr,
        io.Fonts->GetGlyphRangesCyrillic());
    io.FontDefault = interRegular;
    ImGui::StyleColorsLight();
    ImGuiStyle& style = ImGui::GetStyle();
    style.ScaleAllSizes(1.3f);
    style.CellPadding = ImVec2(12.0f, 8.0f);
    style.ItemSpacing = ImVec2(10.0f, 8.0f);
    style.FramePadding = ImVec2(10.0f, 6.0f);
    style.WindowRounding = 8.0f;
    style.ChildRounding = 8.0f;
    style.PopupRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.TabRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.Colors[ImGuiCol_WindowBg] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_ChildBg] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_PopupBg] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_TitleBg] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_TitleBgActive] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_FrameBg] = ImVec4(0.92f, 0.87f, 0.78f, 1.0f);
    style.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.90f, 0.84f, 0.74f, 1.0f);
    style.Colors[ImGuiCol_FrameBgActive] = ImVec4(0.88f, 0.82f, 0.70f, 1.0f);
    style.Colors[ImGuiCol_TableHeaderBg] = ImVec4(1.0f, 0.96f, 0.91f, 1.0f);
    style.Colors[ImGuiCol_Tab] = ImVec4(0.702f, 0.820f, 0.686f, 1.0f);
    style.Colors[ImGuiCol_TabHovered] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_TabSelected] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_Button] = ImVec4(0.702f, 0.820f, 0.686f, 1.0f);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_ButtonActive] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_Header] = ImVec4(0.702f, 0.820f, 0.686f, 1.0f);
    style.Colors[ImGuiCol_HeaderHovered] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_HeaderActive] = ImVec4(0.761f, 0.878f, 0.745f, 1.0f);
    style.Colors[ImGuiCol_Border] = ImVec4(0.702f, 0.820f, 0.686f, 1.0f);
    ImGui_ImplWin32_Init(hWnd);
    ImGui_ImplOpenGL3_Init("#version 130");
    SeedData();

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));
    while (msg.message != WM_QUIT) {
        if (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        if (!isLoggedIn) {
            DrawLogin();
        } else {
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(io.DisplaySize);
            ImGui::Begin("Питомник растений", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar);
            const char* adminTabs[] = { "Обзор", "Растения", "Сорта", "Партии", "Места", "Поставщики", "Заказы" };
            const char* buyerTabs[] = { "Каталог", "Заказы" };
            const char** tabs = isAdmin ? adminTabs : buyerTabs;
            int tabCount = isAdmin ? 7 : 2;
            if (currentTab >= tabCount) currentTab = 0;
            for (int i = 0; i < tabCount; ++i) {
                if (i > 0) ImGui::SameLine();
                bool selected = (currentTab == i);
                ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
                if (selected) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.42f, 0.19f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.31f, 0.13f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.97f, 0.95f, 1.0f));
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.91f, 0.84f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.80f, 0.88f, 0.79f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.75f, 0.85f, 0.74f, 1.0f));
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.08f, 0.21f, 0.10f, 1.0f));
                }
                ImGui::PushFont(playfairFont);
                if (ImGui::Button(tabs[i])) currentTab = i;
                ImGui::PopFont();
                ImGui::PopStyleColor(4);
                ImGui::PopStyleVar();
            }
            ImGui::SameLine();
            float avail = ImGui::GetContentRegionAvail().x;
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - 260.0f);
            ImGui::Text("Роль: %s", isAdmin ? "Администратор" : "Покупатель");
            ImGui::SameLine();
            if (ImGui::Button("Выйти")) {
                isLoggedIn = false;
                isAdmin = false;
                loginBuf[0] = '\0';
                passwordBuf[0] = '\0';
                cartPlantIds.clear();
                currentTab = 0;
            }
            ImGui::Separator();
            ImGui::BeginChild("PageCard", ImVec2(0, 0), false);
            if (isAdmin) {
                switch (currentTab) {
                    case 0: DrawDashboard(); break;
                    case 1: DrawPlantsTab(); break;
                    case 2: DrawVarietiesTab(); break;
                    case 3: DrawBatchesTab(); break;
                    case 4: DrawLocationsTab(); break;
                    case 5: DrawSuppliersTab(); break;
                    case 6: DrawOrdersTab(); break;
                }
            } else {
                if (currentTab == 0) DrawBuyerCatalog();
                else DrawOrdersTab();
            }
            ImGui::EndChild();
            ImGui::End();
        }

        DrawPlantDetail();
        DrawVarietyDetail();

        ImGui::Render();
        glViewport(0, 0, (int)io.DisplaySize.x, (int)io.DisplaySize.y);
        glClearColor(1.0f, 0.96f, 0.91f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SwapBuffers(hDC);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(hRC);
    ReleaseDC(hWnd, hDC);
    DestroyWindow(hWnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    nursery.clearAll();
    return 0;
}
