#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <climits>
#include <functional>

using namespace std;

struct Denomination {
    int value;
    int count;
};
vector<Denomination> parseWallet(const string& json, size_t& pos) {
    vector<Denomination> wallet;
    pos = json.find("\"wallet\"", pos);
    if (pos == string::npos) return wallet;
    pos = json.find('[', pos);
    if (pos == string::npos) return wallet;
    pos++;
    
    while (pos < json.length()) {
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r' || json[pos] == '\t' || json[pos] == ',')) pos++;
        if (json[pos] == ']') break;
        if (json[pos] != '[') { pos++; continue; }
        pos++;
        
        int value = 0, count = 0;
        while (pos < json.length() && json[pos] >= '0' && json[pos] <= '9') {
            value = value * 10 + (json[pos] - '0');
            pos++;
        }
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r' || json[pos] == '\t' || json[pos] == ',')) pos++;
        while (pos < json.length() && json[pos] >= '0' && json[pos] <= '9') {
            count = count * 10 + (json[pos] - '0');
            pos++;
        }
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r' || json[pos] == '\t')) pos++;
        if (pos < json.length() && json[pos] == ']') pos++;
        wallet.push_back({value, count});
    }
    return wallet;
}

long long parseAmount(const string& json, size_t& pos) {
    pos = json.find("\"amount\"", pos);
    if (pos == string::npos) return 0;
    pos = json.find(':', pos);
    if (pos == string::npos) return 0;
    pos++;
    while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r' || json[pos] == '\t')) pos++;
    
    long long amount = 0;
    while (pos < json.length() && json[pos] >= '0' && json[pos] <= '9') {
        amount = amount * 10 + (json[pos] - '0');
        pos++;
    }
    return amount;
}

string parseStrategy(const string& json, size_t& pos) {
    pos = json.find("\"strategy\"", pos);
    if (pos == string::npos) return "";
    pos = json.find(':', pos);
    if (pos == string::npos) return "";
    pos++;
    while (pos < json.length() && (json[pos] == ' ' || json[pos] == '\n' || json[pos] == '\r' || json[pos] == '\t')) pos++;
    
    if (json[pos] != '"') return "";
    pos++;
    string strategy;
    while (pos < json.length() && json[pos] != '"') {
        strategy += json[pos];
        pos++;
    }
    return strategy;
}

vector<pair<int,int>> solveMaxMin(const vector<Denomination>& wallet, long long amount, bool maxStrategy) {
    vector<Denomination> w = wallet;
    if (maxStrategy) {
        sort(w.begin(), w.end(), [](const Denomination& a, const Denomination& b) {
            return a.value > b.value;
        });
    } else {
        sort(w.begin(), w.end(), [](const Denomination& a, const Denomination& b) {
            return a.value < b.value;
        });
    }
    
    int n = w.size();
    map<long long, vector<int>> dp;
    map<long long, long long> parent;
    dp[0] = vector<int>(n, 0);
    parent[0] = -1;
    vector<long long> sums = {0};
    
    for (int idx = 0; idx < n; idx++) {
        int val = w[idx].value;
        int maxCnt = w[idx].count;
        
        vector<pair<long long, vector<int>>> newStates;
        for (long long s : sums) {
            if (dp.find(s) == dp.end()) continue;
            long long newSum = s;
            for (int k = 1; k <= maxCnt; k++) {
                newSum += val;
                if (newSum > amount) break;
                
                vector<int> newCounts = dp[s];
                newCounts[idx] = k;
                
                if (dp.find(newSum) == dp.end()) {
                    dp[newSum] = newCounts;
                    parent[newSum] = s;
                    newStates.push_back({newSum, newCounts});
                }
            }
        }
        for (auto& ns : newStates) {
            sums.push_back(ns.first);
        }
    }
    if (dp.find(amount) == dp.end()) {
        return {};
    }
    
    map<int, int> result;
    long long cur = amount;
    while (cur > 0) {
        long long prev = parent[cur];
        for (int i = 0; i < n; i++) {
            if (dp[cur][i] != dp[prev][i]) {
                result[w[i].value] = dp[cur][i] - dp[prev][i];
                break;
            }
        }
        cur = prev;
    }
    
    vector<pair<int,int>> res;
    for (auto& p : result) {
        res.push_back(p);
    }
    return res;
}

vector<pair<int,int>> solveUniform(const vector<Denomination>& wallet, long long amount) {
    int n = wallet.size();
    
    vector<Denomination> w = wallet;
    sort(w.begin(), w.end(), [](const Denomination& a, const Denomination& b) {
        return a.value < b.value;
    });
    
    vector<int> bestCounts;
    int bestDiff = INT_MAX;
    vector<int> counts(n, 0);
    
    // рекурсивный перебор
    function<void(int, long long)> dfs = [&](int idx, long long sum) {
        if (sum == amount) {
            // вычисляем min и max с учётом всех номиналов (включая нулевые)
            int curMin = INT_MAX;
            int curMax = 0;
            for (int i = 0; i < n; i++) {
                curMin = min(curMin, counts[i]);
                curMax = max(curMax, counts[i]);
            }
            int diff = curMax - curMin;
            if (diff < bestDiff) {
                bestDiff = diff;
                bestCounts = counts;
            }
            return;
        }
        
        if (idx >= n || sum > amount) return;
        
        int val = w[idx].value;
        int maxCnt = w[idx].count;
        
        for (int k = 0; k <= maxCnt; k++) {
            long long newSum = sum + (long long)val * k;
            if (newSum > amount) break;
            counts[idx] = k;
            dfs(idx + 1, newSum);
        }
        
        counts[idx] = 0;
    };
    
    dfs(0, 0);
    
    if (bestCounts.empty()) {
        return {};
    }
    map<int, int> resultMap;
    for (int i = 0; i < n; i++) {
        if (bestCounts[i] > 0) {
            resultMap[w[i].value] = bestCounts[i];
        }
    }
    
    vector<pair<int,int>> result;
    for (auto& p : resultMap) {
        result.push_back(p);
    }
    return result;
}

int main() {
    ifstream inFile("input2.json");
    if (!inFile.is_open()) {
        cerr << "Error: cannot open input.json" << endl;
        return 1;
    }
    
    string content((istreambuf_iterator<char>(inFile)), istreambuf_iterator<char>());
    inFile.close();
    
    size_t pos = 0;
    vector<Denomination> wallet = parseWallet(content, pos);
    long long amount = parseAmount(content, pos);
    string strategy = parseStrategy(content, pos);
    vector<pair<int,int>> result;
    
    if (strategy == "MAX") {
        result = solveMaxMin(wallet, amount, true);
    } else if (strategy == "MIN") {
        result = solveMaxMin(wallet, amount, false);
    } else if (strategy == "UNIFORM") {
        result = solveUniform(wallet, amount);
    }
    
    ofstream outFile("output2.json");
    outFile << "[\n";
    outFile << "  {\n";
    outFile << "    \"dispense\": [";
    
    if (result.empty()) {
        outFile << "]\n";
    } else {
        for (size_t i = 0; i < result.size(); i++) {
            outFile << "[" << result[i].first << ", " << result[i].second << "]";
            if (i != result.size() - 1) outFile << ", ";
        }
        outFile << "]\n";
    }
    
    outFile << "  }\n";
    outFile << "]\n";
    outFile.close();
    
    return 0;
}