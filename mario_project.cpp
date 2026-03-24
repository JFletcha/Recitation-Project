#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include "json.hpp"

using namespace std;
using json = nlohmann::json;

struct Run {
    string game;
    string category;
    double timeSeconds;
    string date;
    string platform;
    bool verified;
};

// ---------- Utility Functions ----------

string trim(const string& s) {
    size_t start = 0;
    while (start < s.size() && isspace(static_cast<unsigned char>(s[start]))) {
        start++;
    }

    size_t end = s.size();
    while (end > start && isspace(static_cast<unsigned char>(s[end - 1]))) {
        end--;
    }

    return s.substr(start, end - start);
}

string toLowerCase(string s) {
    transform(s.begin(), s.end(), s.begin(),
              [](unsigned char c) { return static_cast<char>(tolower(c)); });
    return s;
}

string normalizeGameInput(const string& input) {
    string s = toLowerCase(trim(input));

    if (s == "sm64" || s == "super mario 64") {
        return "SM64";
    }
    if (s == "smb3" || s == "super mario bros 3" || s == "super mario bros. 3") {
        return "SMB3";
    }
    if (s == "smo" || s == "super mario odyssey") {
        return "SMO";
    }

    return "";
}

string normalizeCategoryInput(const string& input, const string& game) {
    string s = toLowerCase(trim(input));

    if (game == "SM64") {
        if (s == "120 star" || s == "120") {
            return "120 Star";
        }
        if (s == "0 star" || s == "0") {
            return "0 Star";
        }
    } else {
        if (s == "any%" || s == "any") {
            return "Any%";
        }
        if (s == "100%" || s == "100") {
            return "100%";
        }
    }

    return "";
}

// ---------- JSON Loading ----------

vector<Run> loadRunsFromJson(const string& filename, const string& game, const string& category) {
    vector<Run> runs;

    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: could not open file " << filename << endl;
        return runs;
    }

    json j;
    try {
        file >> j;
    } catch (const exception& e) {
        cerr << "Error: invalid JSON in " << filename << endl;
        return runs;
    }

    if (!j.contains("data") || !j["data"].contains("runs") || !j["data"]["runs"].is_array()) {
        cerr << "Error: unexpected JSON structure in " << filename << endl;
        return runs;
    }

    for (const auto& entry : j["data"]["runs"]) {
        if (!entry.contains("run")) {
            continue;
        }

        const auto& runObj = entry["run"];

        if (!runObj.contains("times") || !runObj["times"].contains("primary_t")) {
            continue;
        }

        if (runObj["times"]["primary_t"].is_null()) {
            continue;
        }

        Run r;
        r.game = game;
        r.category = category;
        r.timeSeconds = runObj["times"]["primary_t"].get<double>();

        if (runObj.contains("date") && !runObj["date"].is_null()) {
            r.date = runObj["date"].get<string>();
        } else {
            r.date = "Unknown";
        }

        // Speedrun JSON platform is often an ID, not a friendly platform name.
        if (runObj.contains("system") &&
            runObj["system"].contains("platform") &&
            !runObj["system"]["platform"].is_null()) {
            if (runObj["system"]["platform"].is_string()) {
                r.platform = runObj["system"]["platform"].get<string>();
            } else {
                r.platform = "Unknown";
            }
        } else {
            r.platform = "Unknown";
        }

        // Default to true so runs are not accidentally filtered out.
        r.verified = true;
        if (runObj.contains("status") &&
            runObj["status"].contains("status") &&
            !runObj["status"]["status"].is_null() &&
            runObj["status"]["status"].is_string()) {
            string status = runObj["status"]["status"].get<string>();
            r.verified = (status == "verified");
        }

        runs.push_back(r);
    }

    return runs;
}

// ---------- Filtering ----------

vector<Run> filterRuns(const vector<Run>& runs, const string& game, const string& category, bool verifiedOnly) {
    vector<Run> filtered;

    for (const Run& r : runs) {
        if (r.game == game && r.category == category) {
            if (!verifiedOnly || r.verified) {
                filtered.push_back(r);
            }
        }
    }

    return filtered;
}

// ---------- Statistics ----------

double computeAverage(const vector<Run>& runs) {
    if (runs.empty()) {
        return 0.0;
    }

    double sum = 0.0;
    for (const Run& r : runs) {
        sum += r.timeSeconds;
    }

    return sum / runs.size();
}

double computeMin(const vector<Run>& runs) {
    if (runs.empty()) {
        return 0.0;
    }

    double minVal = runs[0].timeSeconds;
    for (const Run& r : runs) {
        if (r.timeSeconds < minVal) {
            minVal = r.timeSeconds;
        }
    }

    return minVal;
}

double computeMax(const vector<Run>& runs) {
    if (runs.empty()) {
        return 0.0;
    }

    double maxVal = runs[0].timeSeconds;
    for (const Run& r : runs) {
        if (r.timeSeconds > maxVal) {
            maxVal = r.timeSeconds;
        }
    }

    return maxVal;
}

double computeStdDev(const vector<Run>& runs) {
    if (runs.empty()) {
        return 0.0;
    }

    double mean = computeAverage(runs);
    double sumSq = 0.0;

    for (const Run& r : runs) {
        double diff = r.timeSeconds - mean;
        sumSq += diff * diff;
    }

    return sqrt(sumSq / runs.size());
}

void printStats(const vector<Run>& runs, const string& game, const string& category) {
    if (runs.empty()) {
        cout << "\nNo runs found for " << game << " / " << category << ".\n";
        return;
    }

    double avg = computeAverage(runs);
    double minVal = computeMin(runs);
    double maxVal = computeMax(runs);
    double range = maxVal - minVal;
    double stdDev = computeStdDev(runs);

    cout << fixed << setprecision(2);
    cout << "\n===== Statistics for " << game << " / " << category << " =====\n";
    cout << "Number of runs: " << runs.size() << endl;
    cout << "Average time: " << avg << " seconds" << endl;
    cout << "Fastest time: " << minVal << " seconds" << endl;
    cout << "Slowest time: " << maxVal << " seconds" << endl;
    cout << "Range: " << range << " seconds" << endl;
    cout << "Standard deviation: " << stdDev << endl;
}

void compareCategories(const vector<Run>& runs, const string& game, bool verifiedOnly) {
    string cat1;
    string cat2;

    if (game == "SM64") {
        cat1 = "0 Star";
        cat2 = "120 Star";
    } else if (game == "SMB3" || game == "SMO") {
        cat1 = "Any%";
        cat2 = "100%";
    } else {
        cout << "\nInvalid game for comparison.\n";
        return;
    }

    vector<Run> first = filterRuns(runs, game, cat1, verifiedOnly);
    vector<Run> second = filterRuns(runs, game, cat2, verifiedOnly);

    if (first.empty() || second.empty()) {
        cout << "\nNot enough data to compare categories for " << game << ".\n";
        return;
    }

    double avg1 = computeAverage(first);
    double avg2 = computeAverage(second);

    cout << fixed << setprecision(2);
    cout << "\n===== Category Comparison for " << game << " =====\n";
    cout << cat1 << " average: " << avg1 << " seconds" << endl;
    cout << cat2 << " average: " << avg2 << " seconds" << endl;

    if (avg1 != 0.0) {
        double percentIncrease = ((avg2 - avg1) / avg1) * 100.0;
        cout << "Percent increase from " << cat1 << " to " << cat2 << ": "
             << percentIncrease << "%\n";
    }
}

// ---------- Menu ----------

void printMenu() {
    cout << "\n===== Mario Speedrun Analysis =====\n";
    cout << "1. View statistics for one game/category\n";
    cout << "2. Compare default categories within a game\n";
    cout << "3. Show loaded dataset summary\n";
    cout << "4. Exit\n";
    cout << "Enter choice: ";
}

void printDatasetSummary(const vector<Run>& allRuns) {
    cout << "\n===== Loaded Dataset Summary =====\n";
    cout << "Total runs loaded: " << allRuns.size() << endl;

    int sm64_120 = filterRuns(allRuns, "SM64", "120 Star", false).size();
    int sm64_0   = filterRuns(allRuns, "SM64", "0 Star", false).size();
    int smb3_any = filterRuns(allRuns, "SMB3", "Any%", false).size();
    int smb3_100 = filterRuns(allRuns, "SMB3", "100%", false).size();
    int smo_any  = filterRuns(allRuns, "SMO", "Any%", false).size();
    int smo_100  = filterRuns(allRuns, "SMO", "100%", false).size();

    cout << "SM64 / 120 Star: " << sm64_120 << endl;
    cout << "SM64 / 0 Star: " << sm64_0 << endl;
    cout << "SMB3 / Any%: " << smb3_any << endl;
    cout << "SMB3 / 100%: " << smb3_100 << endl;
    cout << "SMO / Any%: " << smo_any << endl;
    cout << "SMO / 100%: " << smo_100 << endl;
}

// ---------- Main ----------

int main() {
    vector<Run> allRuns;
    vector<Run> temp;

    temp = loadRunsFromJson("sm64_any.json", "SM64", "120 Star");
    cout << "Loaded " << temp.size() << " runs from sm64_any.json as SM64 / 120 Star\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    temp = loadRunsFromJson("sm64_100.json", "SM64", "0 Star");
    cout << "Loaded " << temp.size() << " runs from sm64_100.json as SM64 / 0 Star\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    temp = loadRunsFromJson("smb3_any.json", "SMB3", "Any%");
    cout << "Loaded " << temp.size() << " runs from smb3_any.json as SMB3 / Any%\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    temp = loadRunsFromJson("smb3_100.json", "SMB3", "100%");
    cout << "Loaded " << temp.size() << " runs from smb3_100.json as SMB3 / 100%\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    temp = loadRunsFromJson("smo_any.json", "SMO", "Any%");
    cout << "Loaded " << temp.size() << " runs from smo_any.json as SMO / Any%\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    temp = loadRunsFromJson("smo_100.json", "SMO", "100%");
    cout << "Loaded " << temp.size() << " runs from smo_100.json as SMO / 100%\n";
    allRuns.insert(allRuns.end(), temp.begin(), temp.end());

    if (allRuns.empty()) {
        cerr << "\nNo data loaded. Check that your JSON files are present and valid.\n";
        return 1;
    }

    printDatasetSummary(allRuns);

    int choice = 0;

    while (choice != 4) {
        printMenu();

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input.\n";
            continue;
        }
        cin.ignore(10000, '\n');

        if (choice == 1) {
            string rawGame;
            string rawCategory;
            string game;
            string category;
            char verifiedChoice;
            bool verifiedOnly = true;

            cout << "Enter game (SM64, SMB3, or SMO): ";
            getline(cin, rawGame);
            game = normalizeGameInput(rawGame);

            if (game.empty()) {
                cout << "Invalid game.\n";
                continue;
            }

            if (game == "SM64") {
                cout << "Enter category (120 Star or 0 Star): ";
            } else {
                cout << "Enter category (Any% or 100%): ";
            }

            getline(cin, rawCategory);
            category = normalizeCategoryInput(rawCategory, game);

            if (category.empty()) {
                cout << "Invalid category for that game.\n";
                continue;
            }

            cout << "Verified runs only? (y/n): ";
            cin >> verifiedChoice;
            cin.ignore(10000, '\n');

            verifiedOnly = (verifiedChoice == 'y' || verifiedChoice == 'Y');

            vector<Run> filtered = filterRuns(allRuns, game, category, verifiedOnly);
            printStats(filtered, game, category);

        } else if (choice == 2) {
            string rawGame;
            string game;
            char verifiedChoice;
            bool verifiedOnly = true;

            cout << "Enter game to compare (SM64, SMB3, or SMO): ";
            getline(cin, rawGame);
            game = normalizeGameInput(rawGame);

            if (game.empty()) {
                cout << "Invalid game.\n";
                continue;
            }

            cout << "Verified runs only? (y/n): ";
            cin >> verifiedChoice;
            cin.ignore(10000, '\n');

            verifiedOnly = (verifiedChoice == 'y' || verifiedChoice == 'Y');

            compareCategories(allRuns, game, verifiedOnly);

        } else if (choice == 3) {
            printDatasetSummary(allRuns);

        } else if (choice == 4) {
            cout << "Exiting program.\n";

        } else {
            cout << "Invalid choice.\n";
        }
    }

    return 0;
}