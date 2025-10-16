// pipeline_app.cpp
// Simplified console app: Pipe and Station
// Build: g++ -std=c++17 pipeline_app.cpp -o pipeline_app

#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <limits>
#include <regex>
#include <algorithm>
#include <cctype>

// ---------- structures ----------

struct Pipe {
    std::string name;
    double length_km = 0.0;
    int diameter_mm = 0;
    bool in_repair = false;

    void print() const {
        std::cout << "Pipe: " << name << '\n';
        std::cout << "  Length (km): " << length_km << '\n';
        std::cout << "  Diameter (mm): " << diameter_mm << '\n';
        std::cout << "  In repair: " << (in_repair ? "Yes" : "No") << '\n';
    }
};

struct Station {
    std::string name;
    int workshops_total = 0;
    int workshops_running = 0;
    int station_class = 0;

    void print() const {
        std::cout << "Station: " << name << '\n';
        std::cout << "  Workshops total: " << workshops_total << '\n';
        std::cout << "  Workshops running: " << workshops_running << '\n';
        std::cout << "  Station class: " << station_class << '\n';
    }
};

// ---------- input helpers ----------

std::string readLineTrimmed(const std::string &prompt) {
    std::string s;
    std::cout << prompt;
    std::getline(std::cin, s);
    // trim both ends
    size_t start = s.find_first_not_of(" \t\r\n");
    size_t end = s.find_last_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    return s.substr(start, end - start + 1);
}

bool strEqualsIgnoreCase(const std::string &a, const std::string &b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i])))
            return false;
    return true;
}

int readIntInRange(const std::string &prompt, int minVal, int maxVal) {
    std::regex re_positive(R"(^\+?\d+$)");
    std::regex re_signed(R"(^[+-]?\d+$)");
    while (true) {
        std::string s = readLineTrimmed(prompt);
        if (s.empty()) {
            std::cout << "Invalid input. Enter an integer.\n";
            continue;
        }
        // validate characters: allow sign only when minVal < 0
        bool validFormat = false;
        if (minVal < 0) validFormat = std::regex_match(s, re_signed);
        else validFormat = std::regex_match(s, re_positive);
        if (!validFormat) {
            std::cout << "Invalid input. Enter digits only (no letters or symbols).\n";
            continue;
        }
        try {
            size_t pos;
            long long v = std::stoll(s, &pos);
            if (pos != s.size()) { std::cout << "Invalid integer format.\n"; continue; }
            if (v < minVal || v > maxVal) {
                std::cout << "Number out of range [" << minVal << "," << maxVal << "].\n";
                continue;
            }
            return static_cast<int>(v);
        } catch (...) {
            std::cout << "Invalid integer. Try again.\n";
        }
    }
}

double readDoubleRange(const std::string &prompt, double minVal, double maxVal) {
    // Acceptable forms: 123, +123, 123.45, .45 (we'll require at least one digit)
    // But disallow letters. If negatives allowed (minVal<0), accept leading '-'
    std::regex re_positive(R"(^\+?(\d+(\.\d+)?|\.\d+)$)");
    std::regex re_signed(R"(^[+-]?(\d+(\.\d+)?|\.\d+)$)");
    while (true) {
        std::string s = readLineTrimmed(prompt);
        if (s.empty()) {
            std::cout << "Invalid input. Enter a number (e.g. 12.5).\n";
            continue;
        }
        bool validFormat = (minVal < 0) ? std::regex_match(s, re_signed) : std::regex_match(s, re_positive);
        if (!validFormat) {
            std::cout << "Invalid input. Enter numeric value without letters.\n";
            continue;
        }
        try {
            size_t pos;
            double v = std::stod(s, &pos);
            if (pos != s.size()) { std::cout << "Invalid number format.\n"; continue; }
            if (v < minVal || v > maxVal) {
                std::cout << "Number out of allowed range.\n";
                continue;
            }
            return v;
        } catch (...) {
            std::cout << "Invalid number. Try again.\n";
        }
    }
}

bool readYesNo(const std::string &prompt) {
    while (true) {
        std::string s = readLineTrimmed(prompt + " (y/n): ");
        if (s.empty()) continue;
        // accept "y","n","yes","no" case-insensitive
        if (s.size() == 1) {
            char c = std::tolower(static_cast<unsigned char>(s[0]));
            if (c == 'y') return true;
            if (c == 'n') return false;
        }
        if (strEqualsIgnoreCase(s, "yes")) return true;
        if (strEqualsIgnoreCase(s, "no")) return false;
        std::cout << "Please answer y/n.\n";
    }
}

// ---------- input operations ----------

Pipe inputPipe() {
    Pipe p;
    while (p.name.empty()) {
        p.name = readLineTrimmed("Enter pipe name (kilometer mark): ");
        if (p.name.empty()) std::cout << "Name cannot be empty.\n";
    }
    p.length_km = readDoubleRange("Enter length in km: ", 0.0, 1e9);
    p.diameter_mm = readIntInRange("Enter diameter in mm: ", 1, 1000000);
    p.in_repair = readYesNo("Is the pipe under repair?");
    return p;
}

Station inputStation() {
    Station s;
    while (s.name.empty()) {
        s.name = readLineTrimmed("Enter station name: ");
        if (s.name.empty()) std::cout << "Name cannot be empty.\n";
    }
    s.workshops_total = readIntInRange("Enter total number of workshops: ", 0, 1000000);
    s.workshops_running = readIntInRange("Enter number of workshops running: ", 0, s.workshops_total);
    s.station_class = readIntInRange("Enter station class (integer): ", 0, 1000000);
    return s;
}

// ---------- save / load plain text ----------

bool saveToFile(const std::string &filename, const Pipe *p, const Station *s) {
    std::ofstream ofs(filename);
    if (!ofs) { std::cout << "Failed to open file for writing.\n"; return false; }
    if (p) {
        ofs << "PIPE\n";
        ofs << p->name << '\n';
        ofs << p->length_km << '\n';
        ofs << p->diameter_mm << '\n';
        ofs << (p->in_repair ? 1 : 0) << '\n';
    }
    if (s) {
        ofs << "STATION\n";
        ofs << s->name << '\n';
        ofs << s->workshops_total << '\n';
        ofs << s->workshops_running << '\n';
        ofs << s->station_class << '\n';
    }
    std::cout << "Saved to file: " << filename << '\n';
    return true;
}

bool loadFromFile(const std::string &filename, Pipe &outP, bool &pLoaded, Station &outS, bool &sLoaded) {
    std::ifstream ifs(filename);
    if (!ifs) { std::cout << "Failed to open file for reading.\n"; return false; }
    pLoaded = false; sLoaded = false;
    std::string line;
    while (std::getline(ifs, line)) {
        if (line == "PIPE") {
            std::string name; if (!std::getline(ifs, name)) break;
            std::string lenS; if (!std::getline(ifs, lenS)) break;
            std::string diamS; if (!std::getline(ifs, diamS)) break;
            std::string inRepS; if (!std::getline(ifs, inRepS)) break;
            try {
                Pipe p;
                p.name = name;
                p.length_km = std::stod(lenS);
                p.diameter_mm = std::stoi(diamS);
                p.in_repair = (std::stoi(inRepS) != 0);
                outP = p; pLoaded = true;
            } catch (...) {
                std::cout << "Data format error for PIPE in file.\n";
            }
        } else if (line == "STATION") {  // Исправлено: убрана лишняя закрывающая скобка
            std::string name; if (!std::getline(ifs, name)) break;
            std::string totalS; if (!std::getline(ifs, totalS)) break;
            std::string runS; if (!std::getline(ifs, runS)) break;
            std::string clsS; if (!std::getline(ifs, clsS)) break;
            try {
                Station st;
                st.name = name;
                st.workshops_total = std::stoi(totalS);
                st.workshops_running = std::stoi(runS);
                st.station_class = std::stoi(clsS);
                if (st.workshops_running > st.workshops_total) st.workshops_running = st.workshops_total;
                outS = st; sLoaded = true;
            } catch (...) {
                std::cout << "Data format error for STATION in file.\n";
            }
        } else {
            // skip unknown lines
        }
    }
    if (!pLoaded && !sLoaded) {
        std::cout << "File does not contain known blocks (PIPE/STATION).\n";
        return false;
    }
    std::cout << "Load finished (found: " << (pLoaded ? "PIPE " : "") << (sLoaded ? "STATION" : "") << ")\n";
    return true;
}

// ---------- menu ----------

void printMenu() {
    std::cout << "\n=== MENU ===\n"
              << "1 - Add / input pipe\n"
              << "2 - Add / input station\n"
              << "3 - View objects\n"
              << "4 - Edit pipe (set in repair)\n"
              << "5 - Edit station (start/stop workshop)\n"
              << "6 - Save to file\n"
              << "7 - Load from file\n"
              << "0 - Exit\n";
}

int readMenuChoice() {
    while (true) {
        std::string s = readLineTrimmed("Choose option: ");
        if (s.empty()) { std::cout << "Enter menu number.\n"; continue; }
        // only digits allowed, reject letters
        std::regex re_digits(R"(^\d+$)");
        if (!std::regex_match(s, re_digits)) { std::cout << "Enter menu number (digits only).\n"; continue; }
        try {
            int v = std::stoi(s);
            return v;
        } catch (...) {
            std::cout << "Invalid menu choice.\n";
        }
    }
}

// ---------- main ----------

int main() {
    Pipe pipe;
    Station station;
    bool hasPipe = false, hasStation = false;
    const std::string defaultFile = "pipeline_data.txt";

    while (true) {
        printMenu();
        int choice = readMenuChoice();
        if (choice == 0) { std::cout << "Exit.\n"; break; }

        switch (choice) {
            case 1:
                pipe = inputPipe();
                hasPipe = true;
                break;
            case 2:
                station = inputStation();
                hasStation = true;
                break;
            case 3:
                if (hasPipe) pipe.print(); else std::cout << "Pipe not set.\n";
                if (hasStation) station.print(); else std::cout << "Station not set.\n";
                break;
            case 4:
                if (!hasPipe) { std::cout << "Add a pipe first (option 1).\n"; break; }
                pipe.in_repair = readYesNo("Set 'in repair' flag?");
                std::cout << "State updated.\n";
                break;
            case 5:
                if (!hasStation) { std::cout << "Add a station first (option 2).\n"; break; }
                std::cout << "a - Start a workshop\nb - Stop a workshop\n";
                {
                    std::string cmd = readLineTrimmed("Choice: ");
                    if (!cmd.empty()) {
                        char c = std::tolower(static_cast<unsigned char>(cmd[0]));
                        if (c == 'a') {
                            if (station.workshops_running < station.workshops_total) {
                                ++station.workshops_running;
                                std::cout << "Workshop started.\n";
                            } else std::cout << "All workshops already running.\n";
                        } else if (c == 'b') {
                            if (station.workshops_running > 0) {
                                --station.workshops_running;
                                std::cout << "Workshop stopped.\n";
                            } else std::cout << "No running workshops.\n";
                        } else std::cout << "Command not recognized.\n";
                    }
                }
                break;
            case 6: {
                std::string fname = readLineTrimmed("File name (Enter - default): ");
                if (fname.empty()) fname = defaultFile;
                if (!hasPipe && !hasStation) { std::cout << "No data to save.\n"; break; }
                saveToFile(fname, hasPipe ? &pipe : nullptr, hasStation ? &station : nullptr);
                break;
            }
            case 7: {
                std::string fname = readLineTrimmed("File name to load (Enter - default): ");
                if (fname.empty()) fname = defaultFile;
                Pipe ptmp; Station stmp; bool pL=false, sL=false;
                if (loadFromFile(fname, ptmp, pL, stmp, sL)) {
                    if (pL) { pipe = ptmp; hasPipe = true; }
                    if (sL) { station = stmp; hasStation = true; }
                }
                break;
            }
            default:
                std::cout << "Unknown menu option.\n";
        }
    }

    return 0;
}