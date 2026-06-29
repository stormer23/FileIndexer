
#include <iostream>
#include <string>
#include <fstream>
#include <chrono>
#include <vector>
#include <unordered_map>
#include <queue>
#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <cmath>
using namespace std;

//User Template
template <typename T>
void printMetric(const string& label, T value) {
    cout << label << ": " << value << endl;
}

//Exception Handling
class IndexerException : public runtime_error {
public:
    IndexerException(const string& msg) : runtime_error(msg) {}
};

//Versioned Indexing 
class VersionedIndex {
private:
    string versionName;
    unordered_map<string, int> index;

public:
    VersionedIndex(const string& name) : versionName(name) {}


    void addWord(const string& word) {
        index[word]++;
    }

    void addWord(const string& word, int count) {
        index[word] += count;
    }

    int getFrequency(const string& word) const {
        auto it = index.find(word);
        return (it != index.end()) ? it->second : 0;
    }

    string getVersionName() const { return versionName; }
    const unordered_map<string, int>& getIndex() const { return index; }
};

//Tokenization
class Tokenizer {
private:
    VersionedIndex& vIndex;
    string leftover; 

public:
    Tokenizer(VersionedIndex& vi) : vIndex(vi), leftover("") {}

    void processBuffer(const vector<char>& buffer, streamsize bytesRead) {
        string currentWord = leftover;
        leftover = "";
        
        for (streamsize i = 0; i < bytesRead; ++i) {
            unsigned char ch = buffer[i];
            if (isalnum(ch)) {
                currentWord += tolower(ch);
            } else {
                if (!currentWord.empty()) {
                    vIndex.addWord(currentWord);
                    currentWord = "";
                }
            }
        }
        leftover = currentWord;
    }

    void finalize() {
        if (!leftover.empty()) {
            vIndex.addWord(leftover);
            leftover = "";
        }
    }
};

//Buffered Reading
class BufferReader {
private:
    int bufferSizeKB;

public:
    BufferReader(int kb) : bufferSizeKB(kb) {

        if (kb < 256 || kb > 1024) {
            throw IndexerException("Buffer size must be between 256 KB and 1024 KB.");
        }
    }

    void readFile(const string& filepath, Tokenizer& tokenizer) {
        ifstream infile(filepath, ios::binary);
        if (!infile.is_open()) {
            throw IndexerException("Failed to open file: " + filepath);
        }

        size_t bytes = bufferSizeKB * 1024;
        vector<char> buffer(bytes);

        while (infile.read(buffer.data(), bytes) || infile.gcount() > 0) {
            tokenizer.processBuffer(buffer, infile.gcount());
        }
        tokenizer.finalize();
    }
    
    int getBufferSizeKB() const { return bufferSizeKB; }
};

//Query Processor
class QueryProcessor {
public:
    virtual void execute() const = 0; 
    virtual ~QueryProcessor() = default;
};

// Word Count
class WordCountQuery : public QueryProcessor {
private:
    const VersionedIndex& vIndex;
    string word;
public:
    WordCountQuery(const VersionedIndex& vi, const string& w) : vIndex(vi), word(w) {}
    
    void execute() const override {
        cout << "Version: " << vIndex.getVersionName() << endl;
        cout << "Count: " << vIndex.getFrequency(word) << endl;
    }
};

// Top K words
class TopKQuery : public QueryProcessor {
private:
    const VersionedIndex& vIndex;
    int k;
public:
    TopKQuery(const VersionedIndex& vi, int kVal) : vIndex(vi), k(kVal) {}
    
    void execute() const override {
        cout << "Version: " << vIndex.getVersionName() << endl;
        
        auto cmp = [](const pair<string, int>& a, const pair<string, int>& b) {
            if (a.second == b.second) return a.first < b.first; 
            return a.second > b.second; // Min-heap
        };
        priority_queue<pair<string, int>, vector<pair<string, int>>, decltype(cmp)> pq(cmp);

        for (const auto& entry : vIndex.getIndex()) {
            pq.push(entry);
            if (pq.size() > (size_t)k) {
                pq.pop();
            }
        }

        vector<pair<string, int>> results;
        while (!pq.empty()) {
            results.push_back(pq.top());
            pq.pop();
        }
        reverse(results.begin(), results.end());

        cout << "Result: Top " << k << " words:" << endl;
        for (const auto& res : results) {
            cout << res.first << " -> " << res.second << endl;
        }
    }
};

// Difference Query
class DifferenceQuery : public QueryProcessor {
private:
    const VersionedIndex& vIndex1;
    const VersionedIndex& vIndex2;
    string word;
public:
    DifferenceQuery(const VersionedIndex& vi1, const VersionedIndex& vi2, const string& w)
        : vIndex1(vi1), vIndex2(vi2), word(w) {}

    void execute() const override {
        int freq1 = vIndex1.getFrequency(word);
        int freq2 = vIndex2.getFrequency(word);
        cout << "Difference (v2-v1): " << freq2 - freq1 << endl;
    }
};


int main(int argc, char* argv[]) {
    auto start_time = chrono::steady_clock::now();

    try {
        string file1, file2, version1, version2, queryType, wordArg;
        int bufferKB = 0, topK = 0;

        
        for (int i = 1; i < argc; ++i) {
            string arg = argv[i];
            if (arg == "--file" && i + 1 < argc) file1 = argv[++i];
            else if (arg == "--file1" && i + 1 < argc) file1 = argv[++i];
            else if (arg == "--file2" && i + 1 < argc) file2 = argv[++i];
            else if (arg == "--version" && i + 1 < argc) version1 = argv[++i];
            else if (arg == "--version1" && i + 1 < argc) version1 = argv[++i];
            else if (arg == "--version2" && i + 1 < argc) version2 = argv[++i];
            else if (arg == "--buffer" && i + 1 < argc) bufferKB = stoi(argv[++i]);
            else if (arg == "--query" && i + 1 < argc) queryType = argv[++i];
            else if (arg == "--word" && i + 1 < argc) wordArg = argv[++i];
            else if (arg == "--top" && i + 1 < argc) topK = stoi(argv[++i]);
        }

        if (bufferKB == 0 || queryType.empty()) {
            throw IndexerException("Missing required arguments: --buffer or --query.");
        }

        BufferReader reader(bufferKB);
        QueryProcessor* query = nullptr; 

        if (queryType == "word") {
            VersionedIndex v1(version1);
            Tokenizer tok1(v1);
            reader.readFile(file1, tok1);
            
            query = new WordCountQuery(v1, wordArg);
            query->execute(); 
            delete query;
        }
        else if (queryType == "top") {
            VersionedIndex v1(version1);
            Tokenizer tok1(v1);
            reader.readFile(file1, tok1);
            
            query = new TopKQuery(v1, topK);
            query->execute();
            delete query;
        }
        else if (queryType == "diff") {
            VersionedIndex v1(version1);
            Tokenizer tok1(v1);
            reader.readFile(file1, tok1);

            VersionedIndex v2(version2);
            Tokenizer tok2(v2);
            reader.readFile(file2, tok2);

            query = new DifferenceQuery(v1, v2, wordArg);
            query->execute();
            delete query;
        }
        else {
            throw IndexerException("Unknown query type. Use 'word', 'top', or 'diff'.");
        }

        printMetric("Allocated buffer size (KB)", bufferKB);

    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return 1;
    }

    auto end_time = chrono::steady_clock::now();
    chrono::duration<double> diff = end_time - start_time;
    printMetric("Total execution time (s)", diff.count());

    return 0;
}
