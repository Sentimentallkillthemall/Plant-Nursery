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
#include <fstream>
#include <map>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdint>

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
static int arrivalVarietyId = -1;
static int selectedVarietyId = -1;
static int orderQty = 1;
static bool showPlantDetail = false;
static bool showVarietyDetail = false;
static bool isLoggedIn = false;
static bool isAdmin = false;
static int currentTab = 0;
static char loginBuf[256] = "";
static char passwordBuf[256] = "";
static std::vector<int> cartPlantIds;
static std::vector<int> buyerCart;

struct UserAccount {
    std::string login;
    std::string passwordHash;
    std::string name;
    std::string phone;
    std::string email;
    bool isAdmin = false;
};

static std::vector<UserAccount> users;
static std::string currentUserLogin;
static std::string currentUserName;
static std::string currentUserPhone;
static std::string currentUserEmail;
static bool authRegisterMode = false;
static bool authShowPassword = false;
static bool authShowPassword2 = false;
static char regNameBuf[256] = "";
static char regPhoneBuf[256] = "";
static char regEmailBuf[256] = "";
static char regPasswordBuf[256] = "";
static char regPassword2Buf[256] = "";
static char authError[512] = "";
static char authInfo[512] = "";
static int authFailedAttempts = 0;

static std::string TrimStr(const std::string& s) {
    size_t b = 0;
    while (b < s.size() && std::isspace((unsigned char)s[b])) ++b;
    size_t e = s.size();
    while (e > b && std::isspace((unsigned char)s[e - 1])) --e;
    return s.substr(b, e - b);
}

static std::string ToLowerStr(std::string s) {
    for (char& c : s) c = (char)std::tolower((unsigned char)c);
    return s;
}

static uint64_t HashPassword(const std::string& login, const std::string& password) {
    uint64_t h = 1469598103934665603ULL;
    auto mix = [&h](unsigned char c) {
        h ^= (uint64_t)c;
        h *= 1099511628211ULL;
    };
    for (char c : login) mix((unsigned char)c);
    mix(0);
    for (char c : password) mix((unsigned char)c);
    return h;
}

static std::string HashToString(uint64_t h) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%016llx", (unsigned long long)h);
    return buf;
}

static bool IsValidLogin(const std::string& login) {
    if (login.size() < 3 || login.size() > 32) return false;
    for (char c : login) {
        unsigned char u = (unsigned char)c;
        if (!(std::isalnum(u) || c == '_' || c == '.' || c == '-')) return false;
    }
    return true;
}

static bool IsValidEmail(const std::string& email) {
    size_t at = email.find('@');
    if (at == std::string::npos || at == 0 || at + 1 >= email.size()) return false;
    if (email.find('@', at + 1) != std::string::npos) return false;
    size_t dot = email.find('.', at + 1);
    if (dot == std::string::npos || dot == at + 1 || dot + 1 >= email.size()) return false;
    for (char c : email) if (std::isspace((unsigned char)c)) return false;
    return true;
}

static const UserAccount* FindUser(const std::string& login) {
    std::string key = ToLowerStr(TrimStr(login));
    for (const auto& u : users) {
        if (ToLowerStr(u.login) == key) return &u;
    }
    return nullptr;
}

static bool SaveUsers() {
    std::ofstream out("users.txt");
    if (!out) return false;
    for (const auto& u : users) {
        out << '"' << u.login << "\" \"" << u.passwordHash << "\" \"" << u.name << "\" \""
            << u.phone << "\" \"" << u.email << "\" " << (u.isAdmin ? 1 : 0) << "\n";
    }
    return true;
}

static std::vector<std::string> SplitQuoted(const std::string& s) {
    std::vector<std::string> tokens;
    std::string cur;
    bool inQuotes = false;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '"') {
            if (inQuotes && i + 1 < s.size() && s[i + 1] == '"') {
                cur += '"';
                ++i;
            } else {
                inQuotes = !inQuotes;
            }
        } else if (c == ' ' && !inQuotes) {
            if (!cur.empty()) {
                tokens.push_back(cur);
                cur.clear();
            }
        } else {
            cur += c;
        }
    }
    if (!cur.empty()) tokens.push_back(cur);
    return tokens;
}

static void LoadUsers() {
    users.clear();
    users.push_back({"admin", HashToString(HashPassword("admin", "1234")), "Администратор", "", "", true});
    std::ifstream in("users.txt");
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        auto p = SplitQuoted(line);
        if (p.size() < 6) continue;
        UserAccount u;
        u.login = p[0];
        u.passwordHash = p[1];
        u.name = p[2];
        u.phone = p[3];
        u.email = p[4];
        u.isAdmin = (p[5] == "1");
        if (ToLowerStr(u.login) == "admin") continue;
        users.push_back(u);
    }
}

static void StartSession(const UserAccount& u) {
    isLoggedIn = true;
    isAdmin = u.isAdmin;
    currentUserLogin = u.login;
    currentUserName = u.name;
    currentUserPhone = u.phone;
    currentUserEmail = u.email;
    currentTab = 0;
    authFailedAttempts = 0;
    authError[0] = '\0';
    authInfo[0] = '\0';
    passwordBuf[0] = '\0';
    regPasswordBuf[0] = '\0';
    regPassword2Buf[0] = '\0';
}

static void EndSession() {
    isLoggedIn = false;
    isAdmin = false;
    currentUserLogin.clear();
    currentUserName.clear();
    currentUserPhone.clear();
    currentUserEmail.clear();
    loginBuf[0] = '\0';
    passwordBuf[0] = '\0';
    regPasswordBuf[0] = '\0';
    regPassword2Buf[0] = '\0';
    authError[0] = '\0';
    authInfo[0] = '\0';
    authFailedAttempts = 0;
    authRegisterMode = false;
    buyerCart.clear();
    cartPlantIds.clear();
    currentTab = 0;
}
static ImFont* playfairFont = nullptr;
static ImFont* playfairBold = nullptr;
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
    ImGui::SetNextWindowSize(ImVec2(460, 0), ImGuiCond_Always);
    ImGui::Begin("Вход в питомник", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_AlwaysAutoResize);
    {
        const char* title = "Питомник растений";
        ImGui::PushFont(playfairLarge);
        ImVec2 titleSize = ImGui::CalcTextSize(title);
        float availW = ImGui::GetContentRegionAvail().x;
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (availW - titleSize.x) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
        ImGui::Text("%s", title);
        ImGui::PopStyleColor();
        ImGui::PopFont();
        float lineW = titleSize.x * 0.72f;
        float lineX = ImGui::GetCursorPosX() + (availW - lineW) * 0.5f;
        ImVec2 p1 = ImGui::GetCursorScreenPos();
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddLine(ImVec2(p1.x + lineX - ImGui::GetCursorPosX(), p1.y + 4.0f),
                    ImVec2(p1.x + lineX - ImGui::GetCursorPosX() + lineW, p1.y + 4.0f),
                    IM_COL32(179, 209, 175, 255), 3.0f);
        ImGui::Dummy(ImVec2(0, 10));
    }
    ImGui::TextDisabled("Войдите или создайте аккаунт покупателя");
    ImGui::Separator();

    float tabW = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x) * 0.5f;
    auto authTabButton = [&](const char* label, bool active) {
        if (active) {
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
        ImGui::PushFont(playfairBold);
        bool clicked = ImGui::Button(label, ImVec2(tabW, 46));
        ImGui::PopFont();
        ImGui::PopStyleColor(4);
        return clicked;
    };
    if (authTabButton("Вход", !authRegisterMode)) {
        authRegisterMode = false;
        authError[0] = '\0';
        authInfo[0] = '\0';
    }
    ImGui::SameLine();
    if (authTabButton("Регистрация", authRegisterMode)) {
        authRegisterMode = true;
        authError[0] = '\0';
        authInfo[0] = '\0';
    }
    ImGui::Dummy(ImVec2(0, 6));

    const ImVec4 errColor(0.620f, 0.165f, 0.169f, 1.0f);
    const ImVec4 okColor(0.118f, 0.337f, 0.133f, 1.0f);
    const ImVec4 hintColor(0.55f, 0.58f, 0.52f, 1.0f);
    bool submit = false;

    if (!authRegisterMode) {
        ImGui::Text("Логин");
        ImGui::SetNextItemWidth(-1);
        if (ImGui::InputTextWithHint("##login", "Введите логин", loginBuf, sizeof(loginBuf), ImGuiInputTextFlags_EnterReturnsTrue)) submit = true;
        ImGui::Text("Пароль");
        ImGui::SetNextItemWidth(-1);
        ImGuiInputTextFlags pwFlags = authShowPassword ? 0 : ImGuiInputTextFlags_Password;
        if (ImGui::InputTextWithHint("##password", "Введите пароль", passwordBuf, sizeof(passwordBuf), pwFlags | ImGuiInputTextFlags_EnterReturnsTrue)) submit = true;
        ImGui::Checkbox("Показать пароль", &authShowPassword);
        if (authFailedAttempts >= 3) {
            ImGui::TextColored(errColor, "Слишком много неудачных попыток. Проверьте логин и пароль.");
        }
        if (authError[0] != '\0') ImGui::TextColored(errColor, "%s", authError);
        if (authInfo[0] != '\0') ImGui::TextColored(okColor, "%s", authInfo);
        ImGui::Dummy(ImVec2(0, 4));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.42f, 0.19f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.31f, 0.13f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.97f, 0.95f, 1.0f));
        if (ImGui::Button("Войти", ImVec2(-1, 44))) submit = true;
        ImGui::PopStyleColor(4);
        ImGui::TextColored(hintColor, "Администратор: admin / 1234");
        if (submit) {
            std::string login = TrimStr(loginBuf);
            std::string password = passwordBuf;
            authError[0] = '\0';
            authInfo[0] = '\0';
            if (login.empty() || password.empty()) {
                snprintf(authError, sizeof(authError), "Введите логин и пароль.");
            } else {
                const UserAccount* u = FindUser(login);
                if (!u) {
                    ++authFailedAttempts;
                    snprintf(authError, sizeof(authError), "Пользователь не найден. Зарегистрируйтесь или проверьте логин.");
                } else if (u->passwordHash != HashToString(HashPassword(u->login, password))) {
                    ++authFailedAttempts;
                    snprintf(authError, sizeof(authError), "Неверный пароль.");
                } else {
                    StartSession(*u);
                }
            }
        }
    } else {
        ImGui::Text("Имя");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##regName", "Как к вам обращаться", regNameBuf, sizeof(regNameBuf));
        ImGui::Text("Логин");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##regLogin", "Минимум 3 символа: буквы, цифры, _ . -", loginBuf, sizeof(loginBuf));
        if (loginBuf[0] != '\0' && !IsValidLogin(TrimStr(loginBuf))) {
            ImGui::TextColored(errColor, "Логин: 3-32 символа, только буквы, цифры, _ . -");
        } else if (loginBuf[0] != '\0' && FindUser(TrimStr(loginBuf))) {
            ImGui::TextColored(errColor, "Такой логин уже занят");
        }
        ImGui::Text("Телефон");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##regPhone", "+375-29-123-45-67", regPhoneBuf, sizeof(regPhoneBuf));
        if (regPhoneBuf[0] != '\0' && !isValidPhone(regPhoneBuf)) {
            ImGui::TextColored(errColor, "Неверный формат телефона. Пример: +375-29-123-45-67");
        }
        ImGui::Text("Email");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputTextWithHint("##regEmail", "you@example.com", regEmailBuf, sizeof(regEmailBuf));
        if (regEmailBuf[0] != '\0' && !IsValidEmail(TrimStr(regEmailBuf))) {
            ImGui::TextColored(errColor, "Неверный формат email");
        }
        ImGui::Text("Пароль");
        ImGui::SetNextItemWidth(-1);
        ImGuiInputTextFlags pwFlags = authShowPassword ? 0 : ImGuiInputTextFlags_Password;
        ImGui::InputTextWithHint("##regPassword", "Минимум 4 символа", regPasswordBuf, sizeof(regPasswordBuf), pwFlags);
        ImGui::Text("Повторите пароль");
        ImGui::SetNextItemWidth(-1);
        ImGuiInputTextFlags pw2Flags = authShowPassword2 ? 0 : ImGuiInputTextFlags_Password;
        ImGui::InputTextWithHint("##regPassword2", "Повторите пароль", regPassword2Buf, sizeof(regPassword2Buf), pw2Flags);
        if (regPassword2Buf[0] != '\0' && std::string(regPasswordBuf) != std::string(regPassword2Buf)) {
            ImGui::TextColored(errColor, "Пароли не совпадают");
        }
        ImGui::Checkbox("Показать пароль", &authShowPassword);
        ImGui::SameLine();
        ImGui::Checkbox("Показать повтор", &authShowPassword2);
        if (authError[0] != '\0') ImGui::TextColored(errColor, "%s", authError);
        if (authInfo[0] != '\0') ImGui::TextColored(okColor, "%s", authInfo);
        ImGui::Dummy(ImVec2(0, 4));
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.42f, 0.19f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.31f, 0.13f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.97f, 0.95f, 1.0f));
        if (ImGui::Button("Создать аккаунт", ImVec2(-1, 44))) submit = true;
        ImGui::PopStyleColor(4);
        if (submit) {
            std::string name = TrimStr(regNameBuf);
            std::string login = TrimStr(loginBuf);
            std::string phone = TrimStr(regPhoneBuf);
            std::string email = TrimStr(regEmailBuf);
            std::string password = regPasswordBuf;
            std::string password2 = regPassword2Buf;
            authError[0] = '\0';
            authInfo[0] = '\0';
            if (name.empty()) {
                snprintf(authError, sizeof(authError), "Укажите имя.");
            } else if (!IsValidLogin(login)) {
                snprintf(authError, sizeof(authError), "Логин: 3-32 символа, только буквы, цифры, _ . -");
            } else if (FindUser(login)) {
                snprintf(authError, sizeof(authError), "Такой логин уже занят. Выберите другой.");
            } else if (!isValidPhone(phone)) {
                snprintf(authError, sizeof(authError), "Неверный формат телефона. Пример: +375-29-123-45-67");
            } else if (!IsValidEmail(email)) {
                snprintf(authError, sizeof(authError), "Неверный формат email.");
            } else if (password.size() < 4) {
                snprintf(authError, sizeof(authError), "Пароль должен быть не короче 4 символов.");
            } else if (password != password2) {
                snprintf(authError, sizeof(authError), "Пароли не совпадают.");
            } else {
                UserAccount u;
                u.login = login;
                u.passwordHash = HashToString(HashPassword(login, password));
                u.name = name;
                u.phone = phone;
                u.email = email;
                u.isAdmin = false;
                users.push_back(u);
                if (!SaveUsers()) {
                    users.pop_back();
                    snprintf(authError, sizeof(authError), "Не удалось сохранить аккаунт в users.txt");
                } else {
                    regNameBuf[0] = regPhoneBuf[0] = regEmailBuf[0] = '\0';
                    StartSession(users.back());
                }
            }
        }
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

    nursery.addLocation("Теплица №1", "теплица", 50, "средняя");
    nursery.addLocation("Оранжерея", "оранжерея", 100, "высокая");
    nursery.addLocation("Теплица №2", "теплица", 40, "низкая");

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
    if (s == "ПРОДАНО" || s == "СПИСАНО" || s == "РАСПРОДАНА" || s == "ОТМЕНЁН")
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
    std::string delayReason;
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
        bool lightMismatch = false;
        bool typeMismatch = false;
        bool hasPlaced = false;
        for (auto* p : nursery.getPlants()) {
            if (p->getBatchId() != b.getId() || p->getStatus() != "АДАПТАЦИЯ") continue;
            for (const auto& loc : nursery.getLocations()) {
                if (loc.getId() == p->getLocationId()) {
                    hasPlaced = true;
                    if (!loc.fitsLight(var->getLightRequirement())) lightMismatch = true;
                    if (!var->fitsLocationType(loc.getType())) typeMismatch = true;
                    break;
                }
            }
        }
        double factor = 1.0;
        if (lightMismatch) factor *= 0.7;
        if (typeMismatch) factor *= 0.8;
        int effectiveDays = static_cast<int>(var->getAdaptationDays() / factor + 0.5);
        std::string ready = b.readyDate(effectiveDays);
        int left = DaysBetween(today, ready);
        std::string object = "Партия " + std::to_string(b.getId()) + " · " + var->getName();
        std::string title = "Партия готова";
        std::string delayReason;
        if (!hasPlaced) {
            title = "Партия без места";
            object += " · растения не размещены";
        } else if (effectiveDays > var->getAdaptationDays()) {
            title = "Партия задерживается";
            char buf[512];
            snprintf(buf, sizeof(buf),
                     "Партия %d (%s) задерживается в адаптации.\n"
                     "Норма сорта: %d дн., с учётом места: %d дн. (задержка +%d дн.).",
                     b.getId(), var->getName().c_str(), var->getAdaptationDays(), effectiveDays,
                     effectiveDays - var->getAdaptationDays());
            delayReason = buf;
            if (lightMismatch) {
                delayReason += "\nОсвещённость места ниже требуемой сортом (нужна: ";
                delayReason += var->getLightRequirement();
                delayReason += ").";
            }
            if (typeMismatch) {
                delayReason += "\nТип места не совпадает с рекомендуемым сортом (нужен: ";
                delayReason += var->getPreferredLocation();
                delayReason += ").";
            }
        }
        events.push_back({ready, title, object, left, delayReason});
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
            if (p->getBatchId() == b.getId() && p->getStatus() != "ПРОДАНО" && p->getStatus() != "СПИСАНО") ++remaining;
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
        ImVec2 barMin = ImGui::GetCursorScreenPos();
        ImGui::ProgressBar(frac, ImVec2(300, 0), "");
        ImVec2 barMax = ImGui::GetItemRectMax();
        ImVec2 textSize = ImGui::CalcTextSize(label);
        ImVec2 textPos(barMin.x + (300.0f - textSize.x) * 0.5f, barMin.y + (barMax.y - barMin.y - textSize.y) * 0.5f);
        ImGui::GetWindowDrawList()->AddText(textPos, IM_COL32(20, 40, 25, 255), label);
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
            if (ev.title == "Партия задерживается" && !ev.delayReason.empty() && ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", ev.delayReason.c_str());
            }
            ImGui::TableNextColumn(); ImGui::Text("%s", ev.object.c_str());
            if (ev.title == "Партия задерживается" && !ev.delayReason.empty() && ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", ev.delayReason.c_str());
            }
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

static int lastBuyerOrderId = -1;
static char lastBuyerOrderInfo[512] = "";
static bool showBuyerOrderSuccess = false;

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
        if (p) cartSum += p->effectivePrice(nursery.getCurrentDate());
    }
    ImGui::Text("Корзина: %d растений, сумма: %.2f BYN", (int)buyerCart.size(), cartSum);
    ImGui::SameLine();
    if (ImGui::Button("Оформить заказ")) ImGui::OpenPopup("Оформление заказа");
    {
        const Order* myOrder = nullptr;
        for (const auto& o : nursery.getOrders()) {
            if (!currentUserName.empty() && o.getClientName() == currentUserName) myOrder = &o;
        }
        if (myOrder) {
            ImGui::Dummy(ImVec2(0, 6));
            ImVec2 panelMin = ImGui::GetCursorScreenPos();
            float panelW = ImGui::GetContentRegionAvail().x;
            ImGui::BeginChild("BuyerOrderStatus", ImVec2(panelW, 64), true);
            ImGui::PushFont(interSemiBold);
            ImGui::Text("Ваш заказ №%d", myOrder->getId());
            ImGui::PopFont();
            ImGui::SameLine();
            ImGui::Text("·");
            ImGui::SameLine();
            ColoredText(myOrder->getStatus());
            ImGui::SameLine();
            ImGui::Text("· срок до %s · сумма %.2f BYN", myOrder->getDueDate().c_str(), myOrder->getTotal());
            if (myOrder->isOverdue(nursery.getCurrentDate())) {
                ImGui::SameLine();
                ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "(просрочен)");
            }
            ImGui::TextDisabled("Статус обновляет администратор питомника");
            ImGui::EndChild();
            ImDrawList* dl = ImGui::GetWindowDrawList();
            ImVec2 panelMax = ImGui::GetItemRectMax();
            dl->AddRect(panelMin, panelMax, IM_COL32(179, 209, 175, 255), 8.0f, 0, 2.0f);
        }
    }
    if (ImGui::BeginPopupModal("Оформление заказа", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::PushFont(playfairFont);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
        ImGui::Text("Ваша корзина");
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::Separator();
        if (buyerCart.empty()) {
            ImGui::TextDisabled("Корзина пуста");
        } else if (ImGui::BeginTable("BuyerCartTable", 4, ImGuiTableFlags_NoBordersInBody)) {
            ImGui::TableSetupColumn("Фото", ImGuiTableColumnFlags_WidthFixed, 64.0f);
            ImGui::TableSetupColumn("Сорт");
            ImGui::TableSetupColumn("Цена", ImGuiTableColumnFlags_WidthFixed, 120.0f);
            ImGui::TableSetupColumn("Действие", ImGuiTableColumnFlags_WidthFixed, 90.0f);
            for (size_t i = 0; i < buyerCart.size(); ) {
                Plant* p = nursery.findPlant(buyerCart[i]);
                if (!p) { buyerCart.erase(buyerCart.begin() + i); continue; }
                const Variety* var = nullptr;
                for (const auto& v : nursery.getVarieties()) if (v.getId() == p->getVarietyId()) { var = &v; break; }
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                GLuint tex = GetVarietyTexture(p->getVarietyId());
                if (tex) {
                    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
                    ImGui::Image((ImTextureID)tex, ImVec2(56, 56));
                    ImGui::PopStyleVar();
                    ImVec2 imgMin = ImGui::GetItemRectMin();
                    ImVec2 imgMax = ImGui::GetItemRectMax();
                    ImDrawList* dl = ImGui::GetWindowDrawList();
                    dl->AddRect(imgMin, imgMax, IM_COL32(179, 209, 175, 255), 6.0f, 0, 1.5f);
                } else {
                    ImGui::TextDisabled("[фото]");
                }
                ImGui::TableNextColumn();
                ImGui::PushFont(interSemiBold);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.09f, 0.26f, 0.20f, 1.0f));
                ImGui::Text("%s", VarietyName(p->getVarietyId()).c_str());
                ImGui::PopStyleColor();
                ImGui::PopFont();
                if (var) {
                    ImGui::PushFont(interRegular);
                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.35f, 0.38f, 0.33f, 1.0f));
                    ImGui::Text("%s", var->getPlantType().c_str());
                    ImGui::PopStyleColor();
                    ImGui::PopFont();
                }
                ImGui::TableNextColumn();
                ImGui::PushFont(interBold);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
                ImGui::Text("%.2f BYN", p->effectivePrice(nursery.getCurrentDate()));
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::TableNextColumn();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.961f, 0.839f, 0.839f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.941f, 0.800f, 0.800f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.922f, 0.761f, 0.761f, 1.0f));
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.45f, 0.12f, 0.12f, 1.0f));
                if (ImGui::Button(("Убрать##" + std::to_string(p->getId())).c_str())) {
                    buyerCart.erase(buyerCart.begin() + i);
                    ImGui::PopStyleColor(4);
                    continue;
                }
                ImGui::PopStyleColor(4);
                ++i;
            }
            ImGui::EndTable();
        }
        ImGui::Text("Итого: %.2f BYN", cartSum);
        if (orderClient[0] == '\0' && !currentUserName.empty()) {
            strncpy_s(orderClient, currentUserName.c_str(), sizeof(orderClient) - 1);
        }
        if (orderPhone[0] == '\0' && !currentUserPhone.empty()) {
            strncpy_s(orderPhone, currentUserPhone.c_str(), sizeof(orderPhone) - 1);
        }
        ImGui::InputText("Имя", orderClient, sizeof(orderClient));
        ImGui::InputText("Телефон", orderPhone, sizeof(orderPhone));
        bool phoneOk = isValidPhone(orderPhone);
        if (orderPhone[0] != '\0' && !phoneOk) {
            ImGui::TextColored(ImVec4(0.620f, 0.165f, 0.169f, 1.0f), "Неверный формат телефона. Пример: +375-29-123-45-67");
        }
        bool canCreate = orderClient[0] != '\0' && phoneOk && !buyerCart.empty();
        if (!canCreate) ImGui::TextColored(ImVec4(0.541f, 0.325f, 0.0f, 1.0f), "Имя, телефон и растения обязательны");
        if (ImGui::Button("Подтвердить заказ")) {
            if (!canCreate) { ShowError("Заполните имя, телефон и выберите растения"); }
            else {
                try {
                    std::vector<OrderItem> items;
                    for (int pid : buyerCart) items.push_back({pid, -1, 1, 0.0});
                    int newOrderId = nursery.createOrder(orderClient, orderPhone, items);
                    const Order* created = nullptr;
                    for (const auto& o : nursery.getOrders()) if (o.getId() == newOrderId) { created = &o; break; }
                    lastBuyerOrderId = newOrderId;
                    if (created) {
                        snprintf(lastBuyerOrderInfo, sizeof(lastBuyerOrderInfo),
                                 "Заказ №%d создан.\nРастений: %d · Сумма: %.2f BYN\nСрок выполнения: до %s",
                                 created->getId(), (int)created->getItems().size(), created->getTotal(), created->getDueDate().c_str());
                    } else {
                        snprintf(lastBuyerOrderInfo, sizeof(lastBuyerOrderInfo), "Заказ №%d создан.", newOrderId);
                    }
                    showBuyerOrderSuccess = true;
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
    if (showBuyerOrderSuccess) {
        ImGui::OpenPopup("Заказ оформлен");
        ImGui::SetNextWindowSize(ImVec2(420, 0), ImGuiCond_Always);
        if (ImGui::BeginPopupModal("Заказ оформлен", &showBuyerOrderSuccess, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::PushFont(playfairFont);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::Text("Спасибо за заказ!");
            ImGui::PopStyleColor();
            ImGui::PopFont();
            ImGui::Separator();
            ImGui::TextWrapped("%s", lastBuyerOrderInfo);
            ImGui::Dummy(ImVec2(0, 6));
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.35f, 0.15f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.42f, 0.19f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.15f, 0.31f, 0.13f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.98f, 0.97f, 0.95f, 1.0f));
            if (ImGui::Button("Отлично", ImVec2(-1, 42))) {
                showBuyerOrderSuccess = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::PopStyleColor(4);
            ImGui::EndPopup();
        }
    }
}

static int plantsSortIdx = 0;

static void DrawPlantsTab() {
    DrawError();
    if (isAdmin) {
        const char* sortNames[] = {
            "По названию сорта", "По ID сорта", "Цена: сначала дешевле", "Цена: сначала дороже",
            "Всего: сначала больше", "Всего: сначала дешевле", "Готово: сначала больше", "Готово: сначала дешевле",
            "Адаптация: сначала больше", "Зарезервировано: сначала больше", "Продано: сначала больше"
        };
        ImGui::Text("Сортировка сортов:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(320.0f);
        ImGui::Combo("##plantsSort", &plantsSortIdx, sortNames, 11);
        ImGui::Separator();
    }
    auto stocks = nursery.stockByVariety();
    auto varietyPrice = [](int varietyId) {
        for (const auto& v : nursery.getVarieties()) if (v.getId() == varietyId) return v.getPrice();
        return 0.0;
    };
    std::sort(stocks.begin(), stocks.end(), [&](const Nursery::VarietyStock& a, const Nursery::VarietyStock& b) {
        switch (plantsSortIdx) {
            case 1:
                if (a.varietyId != b.varietyId) return a.varietyId < b.varietyId;
                break;
            case 2:
                if (varietyPrice(a.varietyId) != varietyPrice(b.varietyId)) return varietyPrice(a.varietyId) < varietyPrice(b.varietyId);
                break;
            case 3:
                if (varietyPrice(a.varietyId) != varietyPrice(b.varietyId)) return varietyPrice(a.varietyId) > varietyPrice(b.varietyId);
                break;
            case 4:
                if (a.total != b.total) return a.total > b.total;
                break;
            case 5:
                if (a.total != b.total) return a.total > b.total;
                if (varietyPrice(a.varietyId) != varietyPrice(b.varietyId)) return varietyPrice(a.varietyId) < varietyPrice(b.varietyId);
                break;
            case 6:
                if (a.ready != b.ready) return a.ready > b.ready;
                break;
            case 7:
                if (a.ready != b.ready) return a.ready > b.ready;
                if (varietyPrice(a.varietyId) != varietyPrice(b.varietyId)) return varietyPrice(a.varietyId) < varietyPrice(b.varietyId);
                break;
            case 8:
                if (a.adapting != b.adapting) return a.adapting > b.adapting;
                break;
            case 9:
                if (a.reserved != b.reserved) return a.reserved > b.reserved;
                break;
            case 10:
                if (a.sold != b.sold) return a.sold > b.sold;
                break;
            default:
                break;
        }
        std::string an = VarietyName(a.varietyId);
        std::string bn = VarietyName(b.varietyId);
        if (an != bn) return an < bn;
        return a.varietyId < b.varietyId;
    });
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
    if (ImGui::BeginTable("LocationsTable", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY)) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("ID");
        ImGui::TableSetupColumn("Название");
        ImGui::TableSetupColumn("Тип");
        ImGui::TableSetupColumn("Заполнено");
        ImGui::TableSetupColumn("Освещённость");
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
            ImVec2 barMin = ImGui::GetCursorScreenPos();
            ImGui::ProgressBar(frac, ImVec2(150, 0), "");
            ImVec2 barMax = ImGui::GetItemRectMax();
            ImVec2 textSize = ImGui::CalcTextSize(label);
            ImVec2 textPos(barMin.x + (150.0f - textSize.x) * 0.5f, barMin.y + (barMax.y - barMin.y - textSize.y) * 0.5f);
            ImGui::GetWindowDrawList()->AddText(textPos, IM_COL32(20, 40, 25, 255), label);
            ImGui::TableNextColumn(); ImGui::Text("%s", l.getLightLevel().c_str());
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
        const char* locTypes[] = { "теплица", "оранжерея", "открытый грунт" };
        ImGui::Combo("Тип", &varietyLocIdx, locTypes, 3);
        ImGui::InputInt("Вместимость", &intVal);
        const char* locLight[] = { "низкая", "средняя", "высокая" };
        ImGui::Combo("Освещённость", &lightIdx, locLight, 3);
        if (ImGui::Button("Добавить")) {
            try {
                nursery.addLocation(buf4, locTypes[varietyLocIdx], intVal, locLight[lightIdx]);
                buf4[0] = '\0';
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

static bool ordersMineOnly = false;

static void DrawOrdersTab() {
    DrawError();
    if (!isAdmin) {
        if (ImGui::Button("Создать заказ")) { cartPlantIds.clear(); ImGui::OpenPopup("Создание заказа"); }
        ImGui::SameLine();
        ImGui::Checkbox("Только мои заказы", &ordersMineOnly);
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
            if (!isAdmin && ordersMineOnly && o.getClientName() != currentUserName) continue;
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
        if (orderClient[0] == '\0' && !currentUserName.empty()) {
            strncpy_s(orderClient, currentUserName.c_str(), sizeof(orderClient) - 1);
        }
        if (orderPhone[0] == '\0' && !currentUserPhone.empty()) {
            strncpy_s(orderPhone, currentUserPhone.c_str(), sizeof(orderPhone) - 1);
        }
        ImGui::InputText("Имя клиента", orderClient, sizeof(orderClient));
        ImGui::InputText("Телефон", orderPhone, sizeof(orderPhone));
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
                ImGui::TableNextColumn(); ImGui::Text("%.2f BYN", p->effectivePrice(nursery.getCurrentDate()));
                ImGui::TableNextColumn(); ImGui::Text(inCart ? "Да" : "—");
            }
            ImGui::EndTable();
        }
        ImGui::Separator();
        double cartTotal = 0.0;
        for (int pid : cartPlantIds) {
            Plant* p = nursery.findPlant(pid);
            if (p) cartTotal += p->effectivePrice(nursery.getCurrentDate());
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
            ImGui::Text("Свет подходит: %s", var && loc->fitsLight(var->getLightRequirement()) ? "да" : "нет");
            ImGui::Text("Тип места подходит: %s", var && var->fitsLocationType(loc->getType()) ? "да" : "нет");
        }
        ImGui::Text("Цена: %.2f BYN", p->effectivePrice(nursery.getCurrentDate()));
        ImGui::Text("Возраст: %d мес", p->getAgeMonths());
        ImGui::Text("Здоровье: "); ImGui::SameLine();
        if (p->getStatus() == "ПРОДАНО" || p->getStatus() == "СПИСАНО") ImGui::Text("—");
        else ColoredText(p->getHealth());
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
        if (isAdmin && p->getStatus() != "СПИСАНО") {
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
                if (p->getStatus() == "ПРОДАНО" || p->getStatus() == "СПИСАНО") ImGui::Text("—");
                else ColoredText(p->getHealth());
                ImGui::TableNextColumn(); ColoredText(p->getStatus());
                ImGui::TableNextColumn();
                if (isAdmin) {
                    if (p->getHealth() != "КАРАНТИН" && p->getStatus() != "ПРОДАНО" && p->getStatus() != "СПИСАНО") {
                        if (ImGui::Button(("В карантин##" + std::to_string(p->getId())).c_str())) {
                            try { p->quarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                        }
                    } else if (p->getHealth() == "КАРАНТИН") {
                        if (ImGui::Button(("Снять##" + std::to_string(p->getId())).c_str())) {
                            try { p->releaseFromQuarantine(); } catch (const NurseryException& e) { ShowError(e.what()); }
                        }
                    }
                    ImGui::SameLine();
                    if (p->getStatus() != "ПРОДАНО" && p->getStatus() != "СПИСАНО") {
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
    playfairBold = io.Fonts->AddFontFromFileTTF("assets/PlayfairDisplay-Bold.ttf", 30.0f, nullptr,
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
    LoadUsers();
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
            const char* buyerTabs[] = { "Каталог" };
            const char** tabs = isAdmin ? adminTabs : buyerTabs;
            int tabCount = isAdmin ? 7 : 1;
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
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - 420.0f);
            ImGui::Text("%s (%s)", currentUserName.empty() ? currentUserLogin.c_str() : currentUserName.c_str(),
                        isAdmin ? "Администратор" : "Покупатель");
            ImGui::SameLine();
            if (ImGui::Button("Выйти")) EndSession();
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
                DrawBuyerCatalog();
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
