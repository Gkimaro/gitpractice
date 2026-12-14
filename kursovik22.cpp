// main.cpp — Rental agreements hash table (open addressing, linear probing)
// Build: g++ -std=c++17 -O2 -o rental main.cpp
//        (VS Code: use the C/C++ extension, or tasks.json with the command above)

#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <cctype>
#include <ctime>
#include <limits>
#include <iomanip>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const int TABLE_SIZE = 23; // prime

// ---------------- Data record ----------------
struct Rental {
    string contractNo;   // "YYYY-NNNN"
    string tenantName;   // ФИО
    string startDate;    // "DD.MM.YYYY"
    int    months = 0;   // срок действия
    bool   occupied = false;
    bool   deleted  = false;
};

// ---------------- Hash table ----------------
class HashTable {
private:
    vector<Rental> table;
    int count = 0; // number of LIVE records

    // Key: all digits of contractNo as a number.
    // IMPORTANT: must depend ONLY on contractNo so lookups are stable.
    long long generateIntKey(const string& contractNo) const {
        string digits;
        for (char c : contractNo)
            if (isdigit(static_cast<unsigned char>(c)))
                digits += c;
        if (digits.empty()) return 0;
        // avoid overflow: keep last 18 digits
        if (digits.size() > 18) digits = digits.substr(digits.size() - 18);
        return stoll(digits);
    }

    // Multiplication method: h(k) = floor(M * frac(k*A)), A = (sqrt(5)-1)/2
    int multiplicationHash(long long key) const {
        const double A = 0.6180339887498949;
        double frac = (key * A) - floor(key * A);
        int idx = static_cast<int>(floor(TABLE_SIZE * frac));
        return (idx % TABLE_SIZE + TABLE_SIZE) % TABLE_SIZE;
    }

    // Find live record index by key; -1 if absent.
    int findIndexByKey(const string& contractNo) const {
        long long key = generateIntKey(contractNo);
        int base = multiplicationHash(key);

        for (int i = 0; i < TABLE_SIZE; ++i) {
            int idx = (base + i) % TABLE_SIZE;
            const Rental& r = table[idx];

            // Truly empty cell => chain ends, key is absent
            if (!r.occupied && !r.deleted) return -1;

            // Deleted tombstone: skip but keep probing
            if (r.deleted) continue;

            // Live cell: compare
            if (r.contractNo == contractNo) return idx;
        }
        return -1;
    }

    // ---------- KMP ----------
    static vector<int> buildPrefix(const string& p) {
        vector<int> pi(p.size(), 0);
        for (size_t i = 1, j = 0; i < p.size(); ++i) {
            while (j > 0 && p[i] != p[j]) j = pi[j - 1];
            if (p[i] == p[j]) ++j;
            pi[i] = static_cast<int>(j);
        }
        return pi;
    }

    static bool kmpContains(const string& text, const string& pattern) {
        if (pattern.empty()) return true;
        if (pattern.size() > text.size()) return false;
        vector<int> pi = buildPrefix(pattern);
        for (size_t i = 0, j = 0; i < text.size(); ++i) {
            while (j > 0 && text[i] != pattern[j]) j = pi[j - 1];
            if (text[i] == pattern[j]) ++j;
            if (j == pattern.size()) return true;
        }
        return false;
    }

    // ---------- Input helpers ----------
    static string trim(const string& s) {
        size_t a = s.find_first_not_of(" \t\r\n");
        if (a == string::npos) return "";
        size_t b = s.find_last_not_of(" \t\r\n");
        return s.substr(a, b - a + 1);
    }

    static bool isDigits(const string& s, size_t from, size_t to) {
        if (from > to || to > s.size()) return false;
        for (size_t i = from; i < to; ++i)
            if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
        return true;
    }

    static bool validContractNo(const string& s) {
        // "YYYY-NNNN", year in [2020, currentYear]
        if (s.size() != 9) return false;
        if (s[4] != '-') return false;
        if (!isDigits(s, 0, 4) || !isDigits(s, 5, 9)) return false;
        int year = stoi(s.substr(0, 4));
        time_t t = time(nullptr);
        tm* lt = localtime(&t);
        int currentYear = lt ? lt->tm_year + 1900 : 2026;
        return year >= 2020 && year <= currentYear;
    }

    static bool validDate(const string& s) {
        // "DD.MM.YYYY"
        if (s.size() != 10) return false;
        if (s[2] != '.' || s[5] != '.') return false;
        if (!isDigits(s, 0, 2) || !isDigits(s, 3, 5) || !isDigits(s, 6, 10)) return false;

        int d = stoi(s.substr(0, 2));
        int m = stoi(s.substr(3, 2));
        int y = stoi(s.substr(6, 4));
        if (y < 1900 || y > 2100) return false;
        if (m < 1 || m > 12) return false;

        static const int dpm[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        int maxd = dpm[m - 1];
        bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
        if (m == 2 && leap) maxd = 29;
        return d >= 1 && d <= maxd;
    }

    static int readIntInRange(const string& prompt, int lo, int hi) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) { cin.clear(); continue; }
            line = trim(line);
            if (line.empty()) continue;
            try {
                size_t pos = 0;
                int v = stoi(line, &pos);
                if (pos != line.size()) throw runtime_error("junk");
                if (v < lo || v > hi) {
                    cout << "Ошибка: значение должно быть в диапазоне ["
                         << lo << ", " << hi << "].\n";
                    continue;
                }
                return v;
            } catch (...) {
                cout << "Ошибка: введите целое число.\n";
            }
        }
    }

    static string readNonEmptyLine(const string& prompt) {
        while (true) {
            cout << prompt;
            string line;
            if (!getline(cin, line)) { cin.clear(); continue; }
            line = trim(line);
            if (!line.empty()) return line;
            cout << "Ошибка: строка не может быть пустой.\n";
        }
    }

public:
    HashTable() : table(TABLE_SIZE) {}

    // ---------- Core operations ----------
    void addRecord() {
        if (count >= TABLE_SIZE) {
            cout << "Ошибка: хеш-таблица заполнена!\n";
            return;
        }

        Rental r;

        // Contract number with validation + duplicate check
        while (true) {
            r.contractNo = readNonEmptyLine("Введите № договора (YYYY-NNNN): ");
            if (!validContractNo(r.contractNo)) {
                cout << "Ошибка: неверный формат номера договора "
                        "(YYYY-NNNN, год 2020..текущий).\n";
                continue;
            }
            if (findIndexByKey(r.contractNo) != -1) {
                cout << "Ошибка: договор с таким номером уже существует!\n";
                return;
            }
            break;
        }

        r.tenantName = readNonEmptyLine("Введите ФИО арендатора: ");

        while (true) {
            r.startDate = readNonEmptyLine("Введите дату начала (DD.MM.YYYY): ");
            if (validDate(r.startDate)) break;
            cout << "Ошибка: неверная дата.\n";
        }

        r.months = readIntInRange("Введите срок действия (1..120 мес.): ", 1, 120);

        long long key = generateIntKey(r.contractNo);
        int base = multiplicationHash(key);

        for (int i = 0; i < TABLE_SIZE; ++i) {
            int idx = (base + i) % TABLE_SIZE;
            if (!table[idx].occupied || table[idx].deleted) {
                table[idx] = r;
                table[idx].occupied = true;
                table[idx].deleted  = false;
                ++count;
                if (i > 0)
                    cout << "Коллизия разрешена линейным опробованием: "
                         << i << " шаг(ов).\n";
                cout << "Запись добавлена в ячейку " << idx << ".\n";
                return;
            }
        }
        cout << "Ошибка: хеш-таблица заполнена!\n";
    }

    void printAll() const {
        cout << "\n--- Все записи ---\n";
        if (count == 0) { cout << "Таблица пуста.\n"; return; }
        for (int i = 0; i < TABLE_SIZE; ++i) {
            const Rental& r = table[i];
            if (r.occupied && !r.deleted) {
                cout << "[" << setw(2) << i << "] "
                     << r.contractNo << " | "
                     << r.tenantName << " | "
                     << r.startDate  << " | "
                     << r.months     << " мес.\n";
            }
        }
        cout << "Всего записей: " << count << " / " << TABLE_SIZE << "\n";
    }

    void deleteRecord() {
        string no = readNonEmptyLine("Введите № договора для удаления: ");
        int idx = findIndexByKey(no);
        if (idx == -1) { cout << "Запись не найдена.\n"; return; }
        table[idx].deleted = true;
        --count;
        cout << "Запись удалена (логически, ячейка " << idx << ").\n";
    }

    void searchByKey() const {
        string no = readNonEmptyLine("Введите № договора для поиска: ");
        int idx = findIndexByKey(no);
        if (idx == -1) { cout << "Запись не найдена.\n"; return; }
        const Rental& r = table[idx];
        cout << "Найдено в ячейке " << idx << ":\n"
             << "  Договор: " << r.contractNo << "\n"
             << "  ФИО:     " << r.tenantName << "\n"
             << "  Дата:    " << r.startDate  << "\n"
             << "  Срок:    " << r.months     << " мес.\n";
    }

    void searchBySurname() const {
        string frag = readNonEmptyLine("Введите фрагмент фамилии (KMP): ");
        bool found = false;
        for (int i = 0; i < TABLE_SIZE; ++i) {
            const Rental& r = table[i];
            if (r.occupied && !r.deleted && kmpContains(r.tenantName, frag)) {
                cout << "  [" << i << "] " << r.contractNo
                     << " | " << r.tenantName << "\n";
                found = true;
            }
        }
        if (!found) cout << "Совпадений не найдено.\n";
    }

    void clearAll() {
        for (auto& r : table) r = Rental();
        count = 0;
        cout << "Все записи удалены.\n";
    }
};

// ---------------- Menu ----------------
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    HashTable ht;
    int choice = -1;

    do {
        cout << "\n===== МЕНЮ =====\n"
             << "1. Добавление записи\n"
             << "2. Просмотр всех записей\n"
             << "3. Удаление записи по ключу\n"
             << "4. Поиск по ключу (№ договора)\n"
             << "5. Поиск по фамилии (KMP)\n"
             << "6. Удаление всех записей\n"
             << "0. Выход\n"
             << "Выберите пункт: ";
        cout.flush();

        string line;
        if (!getline(cin, line)) break;
        line.erase(remove_if(line.begin(), line.end(),
                             [](unsigned char c){ return isspace(c); }),
                   line.end());
        if (line.empty()) continue;
        try {
            size_t pos = 0;
            choice = stoi(line, &pos);
        } catch (...) {
            cout << "Неверный выбор!\n";
            continue;
        }

        switch (choice) {
            case 1: ht.addRecord();       break;
            case 2: ht.printAll();        break;
            case 3: ht.deleteRecord();    break;
            case 4: ht.searchByKey();     break;
            case 5: ht.searchBySurname(); break;
            case 6: ht.clearAll();        break;
            case 0: cout << "Выход...\n"; break;
            default: cout << "Неверный выбор!\n";
        }
    } while (choice != 0);

    return 0;
}