#include <iostream>
#include <fstream>
#include <vector>
#include <algorithm>
#include <string>

using namespace std;

const int INF = 15000;

string readFile(string name) {
    ifstream file(name.c_str());
    if (!file) return "";
    return string((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
}

void writeFile(string name, vector<pair<int, int>> dispense) {
    ofstream file(name.c_str());
    file << "[\n  {\n    \"dispense\": [";
    for (size_t i = 0; i < dispense.size(); i++) {
        if (i > 0) file << ", ";
        file << "[" << dispense[i].first << ", " << dispense[i].second << "]";
    }
    file << "]\n  }\n]\n";
}

vector<pair<int, int>> parseWallet(string json) {
    vector<pair<int, int>> result;
    size_t pos = json.find("\"wallet\"");
    if (pos == string::npos) return result;
    pos += 8;
    while (pos < json.size() && json[pos] != '[') pos++;
    if (pos >= json.size()) return result;
    pos++;

    while (pos < json.size()) {
        while (pos < json.size() && json[pos] != '[' && json[pos] != ']') pos++;
        if (pos >= json.size() || json[pos] == ']') break;

        pos++;
        int denom = 0;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9')
            denom = denom * 10 + (json[pos++] - '0');
        while (pos < json.size() && (json[pos] < '0' || json[pos] > '9')) pos++;
        int count = 0;
        while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9')
            count = count * 10 + (json[pos++] - '0');
        result.push_back(make_pair(denom, count));

        while (pos < json.size() && json[pos] != ']') pos++;
        if (pos < json.size() && json[pos] == ']') pos++;
    }
    return result;
}

int parseAmount(string json) {
    size_t pos = json.find("\"amount\"");
    if (pos == string::npos) return -1;
    pos += 8;
    while (pos < json.size() && (json[pos] < '0' || json[pos] > '9') && json[pos] != '-') pos++;
    if (pos >= json.size()) return -1;
    int result = 0;
    while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9')
        result = result * 10 + (json[pos++] - '0');
    return result;
}

string parseStrategy(string json) {
    size_t pos = json.find("\"strategy\"");
    if (pos == string::npos) return "";
    pos += 10;
    while (pos < json.size() && json[pos] != '"') pos++;
    if (pos >= json.size()) return "";
    pos++;
    string result;
    while (pos < json.size() && json[pos] != '"') result += json[pos++];
    return result;
}

void Max(vector<pair<int, int>> wallet, int index, int remaining, vector<int> used, bool& found, vector<int>& best) {
    if (remaining == 0) {
        if (!found) {
            best = used;
            found = true;
        }
        else {
            for (size_t i = 0; i < used.size(); i++) {
                if (used[i] > best[i]) {
                    best = used;
                    break;
                }
                else if (used[i] < best[i]) {
                    break;
                }
            }
        }
        return;
    }
    if (index >= (int)wallet.size()) return;
    int maxTake = min(wallet[index].second, remaining / wallet[index].first);
    for (int take = maxTake; take >= 0; take--) {
        used[index] = take;
        Max(wallet, index + 1, remaining - take * wallet[index].first, used, found, best);
    }
}

void Min(vector<pair<int, int>> wallet, int index, int remaining, vector<int> used, bool& found, vector<int>& best) {
    if (remaining == 0) {
        if (!found) {
            best = used;
            found = true;
        }
        else {
            for (int i = (int)used.size() - 1; i >= 0; i--) {
                if (used[i] > best[i]) {
                    best = used;
                    break;
                }
                else if (used[i] < best[i]) {
                    break;
                }
            }
        }
        return;
    }
    if (index >= (int)wallet.size()) return;
    int maxTake = min(wallet[index].second, remaining / wallet[index].first);
    for (int take = maxTake; take >= 0; take--) {
        used[index] = take;
        Min(wallet, index + 1, remaining - take * wallet[index].first, used, found, best);
    }
}

void Uniform(vector<pair<int, int>> wallet, int index, int remaining, vector<int> used, int& bestDiff, vector<int>& best) {
    if (remaining == 0) {
        int mn = INF, mx = 0;
        for (size_t i = 0; i < used.size(); i++) {
            mn = min(mn, used[i]);
            mx = max(mx, used[i]);
        }
        int diff = mx - mn;
        if (diff < bestDiff) {
            bestDiff = diff;
            best = used;
        }
        return;
    }
    if (index >= (int)wallet.size()) return;
    int maxTake = min(wallet[index].second, remaining / wallet[index].first);
    for (int take = 0; take <= maxTake; take++) {
        used[index] = take;
        Uniform(wallet, index + 1, remaining - take * wallet[index].first, used, bestDiff, best);
    }
}

vector<pair<int, int>> buildResult(vector<pair<int, int>> wallet, vector<int> used) {
    vector<pair<int, int>> result;
    for (size_t i = 0; i < wallet.size(); i++)
        if (used[i] > 0) result.push_back(make_pair(wallet[i].first, used[i]));
    sort(result.begin(), result.end());
    return result;
}

vector<pair<int, int>> findSolve(vector<pair<int, int>> wallet, int amount, string strategy) {
    if (strategy == "MAX") {
        sort(wallet.begin(), wallet.end(), greater<pair<int, int> >());
        bool found = false;
        vector<int> best;
        Max(wallet, 0, amount, vector<int>(wallet.size(), 0), found, best);
        if (found) return buildResult(wallet, best);
    }
    else if (strategy == "MIN") {
        sort(wallet.begin(), wallet.end());
        bool found = false;
        vector<int> best;
        Min(wallet, 0, amount, vector<int>(wallet.size(), 0), found, best);
        if (found) return buildResult(wallet, best);
    }
    else if (strategy == "UNIFORM") {
        sort(wallet.begin(), wallet.end(), greater<pair<int, int> >());
        int bestDiff = INF;
        vector<int> best;
        Uniform(wallet, 0, amount, vector<int>(wallet.size(), 0), bestDiff, best);
        if (bestDiff != INF) return buildResult(wallet, best);
    }
    return vector<pair<int, int>>();
}

void fileWork(string inputFile, string outputFile) {
    string json = readFile(inputFile);
    if (json.empty()) {
        cout << "Cannot read: " << inputFile << endl;
        writeFile(outputFile, vector<pair<int, int>>());
        return;
    }
    vector<pair<int, int>> wallet = parseWallet(json);
    int amount = parseAmount(json);
    string strategy = parseStrategy(json);
    vector<pair<int, int>> dispense = findSolve(wallet, amount, strategy);

    cout << "Input: " << inputFile << endl;
    cout << "  Wallet: ";
    for (size_t i = 0; i < wallet.size(); i++)
        cout << "[" << wallet[i].first << "," << wallet[i].second << "] ";
    cout << endl;
    cout << "  Amount: " << amount << "  Strategy: " << strategy << endl;
    cout << "  Result: ";
    for (size_t i = 0; i < dispense.size(); i++)
        cout << "[" << dispense[i].first << "," << dispense[i].second << "] ";
    cout << endl;
    cout << "  Output: " << outputFile << endl << endl;

    writeFile(outputFile, dispense);
}

int main() {
    string inputFile = "input.json";
    string outputFile = "output.json";

    ifstream test(inputFile.c_str());
    if (!test.good()) {
        cout << "No input file found: " << inputFile << endl;
        return 1;
    }
    test.close();

    fileWork(inputFile, outputFile);

    return 0;
}
