    #include <iostream>
    #include <unordered_map>
    #include <vector>
    #include <algorithm>
    #include <fstream>
    #include <string>
    #include <conio.h>  // for _getch()

    using namespace std;


            const string GREEN = "\033[32m";
        const string BLUE = "\033[34m";
        const string YELLOW = "\033[33m";
        const string RED = "\033[31m";
        const string RESET = "\033[0m";  // ASCII escape codes for coloring 

    class TrieNode {
    public:
        unordered_map<char, TrieNode*> children;
        bool isEndOfWord;
        int frequency;

        TrieNode() : isEndOfWord(false), frequency(0) {}
    };

    class Trie {
    private:
        TrieNode* root;

        void findWords(TrieNode* node, string input, vector<pair<string, int>>& words) {
            if (node->isEndOfWord) {
                words.push_back({input, node->frequency});
            }

            for (auto& child : node->children) {
                findWords(child.second, input + child.first, words);
            }
        }

    public:
        Trie() {
            root = new TrieNode();
        }

        void insert(const string& word) {
            TrieNode* node = root;
            for (char ch : word) {
                if (node->children.find(ch) == node->children.end()) {
                    node->children[ch] = new TrieNode();
                }
                node = node->children[ch];
            }
            node->isEndOfWord = true;
            node->frequency++;
        }

        bool searchWord(const string& word) {
            TrieNode* node = root;
            for (char ch : word) {
                if (node->children.find(ch) == node->children.end()) {
                    return false;
                }
                node = node->children[ch];
            }
            return node->isEndOfWord;
        }

        void increaseFrequency(const string& word) {


            TrieNode* node = root;
            for (char ch : word) {
                if (node->children.find(ch) == node->children.end()) {
                    return; // word not found
                }
                node = node->children[ch];
            }
            if (node->isEndOfWord) {
                node->frequency++;
            }
        }


        vector<pair<string, int>> search(const string& input) {
            TrieNode* node = root;
            for (char ch : input) {
                if (node->children.find(ch) == node->children.end()) {
                    return {};
                }
                node = node->children[ch];
            }

            vector<pair<string, int>> words;
            findWords(node, input, words);
            return words;
        }

        void findAllWords(TrieNode* node, string currentWord, vector<string>& words) {
            if (node->isEndOfWord) {
                words.push_back(currentWord);
            }
            for (auto& child : node->children) {
                findAllWords(child.second, currentWord + child.first, words);
            }
        }

        vector<string> getAllWords() {
            vector<string> words;
            findAllWords(root, "", words);
            return words;
        }

        void loadFromFile(const string& filename) {
            ifstream file(filename);
            string word;
            while (file >> word) {
                insert(word);
            }
            file.close();
        }

        void saveToFile(const string& filename) {
            ofstream file(filename);
            saveTrie(file, root, "");
            file.close();
        }

        void saveTrie(ofstream& file, TrieNode* node, const string& currentWord) {
            if (node->isEndOfWord) {
                file << currentWord << " " << node->frequency << endl;
            }
            for (auto& child : node->children) {
                saveTrie(file, child.second, currentWord + child.first);
            }
        }
    };



    /*
    int levenshteinDistance(const string& s1, const string& s2, int len1, int len2) {   // recursive function

        if (len1 == 0) return len2;  //base cases 
        if (len2 == 0) return len1; 
    
        if (s1[len1 - 1] == s2[len2 - 1]) {  //case 1
            return levenshteinDistance(s1, s2, len1 - 1, len2 - 1);  //no cost
        } 
        else {
            
            int I_C =levenshteinDistance(s1, s2,len1,len2- 1); // insert cost
            int D_C levenshteinDistance(s1,s2, len1-1,len2); // del cost
            int R_C = levenshteinDistance(s1,s2, len1-1,len2-1); // replace cost

            return 1 + min({I_C, D_C, R_C});
        }
    }*/




    int levenshteinDistance(const string& s1, const string& s2) {    // with 2D Dynamic Programming
        int len1 = s1.size();
        int len2 = s2.size();

        vector<vector<int>> dp(len1 + 1, vector<int>(len2 + 1));

        for (int i = 0; i <= len1; ++i) dp[i][0] = i;
        for (int j = 0; j <= len2; ++j) dp[0][j] = j;

        for (int i = 1; i <= len1; i++) {
            for (int j = 1; j <= len2; ++j) {
                if (s1[i - 1] == s2[j - 1]) {
                    dp[i][j] = dp[i - 1][j - 1];
                } 
                else {
                    dp[i][j] = min({dp[i - 1][j] + 1, dp[i][j - 1] + 1, dp[i - 1][j - 1] + 1});
                }
            }
        }

        return dp[len1][len2];
    }

    

    vector<string> autocomplete(Trie& trie, const string& input) {

        vector<pair<string, int>> results = trie.search(input);
        vector<string> suggestions;

        sort(results.begin(), results.end(), [](const pair<string, int>& a, const pair<string, int>& b) {
            return a.second > b.second; // Sort 
        });

        for (auto& result : results) {
            suggestions.push_back(result.first);
            if (suggestions.size() >= 15) break;
        }

        if (suggestions.empty()) {   // levenshteindistance 
            vector<string> allWords = trie.getAllWords();
            vector<pair<string, int>> closeMatches;
            for (const string& word : allWords) {

                int distance = levenshteinDistance(input, word);

                if (distance <= 2) {
                    closeMatches.push_back({word, distance});
                }
            }

                sort(closeMatches.begin(), closeMatches.end(), [](const pair<string, int>& a, const pair<string, int>& b) {
                                        return a.second < b.second;
                        });
            for (auto& match : closeMatches) {
                suggestions.push_back(match.first);
                if (suggestions.size() >= 15) break;
            }
        }

        return suggestions;
    }

    void clearBox(int rows) {
        cout << "\033[s";  // Save cursor position
        cout << "\033[10;1H";  //[row;columnH
        for (int i = 0; i < rows; ++i) {
            cout << "\033[K";  // Clear entire line
            if (i < rows - 1) cout << "\n";
        }
        cout << "\033[u";  // Restore cursor position
    }


    void displaySuggestions(const vector<string>& suggestions) {
        clearBox(10);
    cout << "\033[2;1H\033[J";  // Move to second line and clear below
        for (size_t i = 0; i < suggestions.size(); ++i) {
            cout << i + 1 << ". " << suggestions[i] << "  "<<endl;
           /// if ((i + 1) % 5 == 0) cout << "\n";  // Newline after every 5 suggestions
        }
        cout.flush();
    }

    void displayFullInput(const string& input) {
    cout << "\033[2K";  
    cout << "\033[1;1H" << input << RESET; 
}

void clearSuggestions() {
    cout << "\033[2;1H\033[J";  
}


string colorWord(const string& word, Trie& trie) {  //VIMP
    if (trie.searchWord(word)) {
        return GREEN + word + RESET;
    }

    vector<string> allWords = trie.getAllWords();
    for (const string& datasetWord : allWords) {
        if (levenshteinDistance(word, datasetWord) <= 1) {
            return YELLOW + word + RESET;
        }
    }
    return RED + word + RESET;
}

void displayLiveInput(const string& input, Trie& trie) {
    cout << "\033[1;1H\033[2K";  

    string coloredInput;
    string currentWord;

    for (char ch : input) {
        if (isspace(ch)) {

            if (!currentWord.empty()) {
                coloredInput += colorWord(currentWord, trie) + " ";
                currentWord.clear();
            }
        } else {
            currentWord += ch;
        }
    }
    if (!currentWord.empty()) {
        coloredInput += colorWord(currentWord, trie);
    }

    cout << coloredInput << flush;  
}



   int main() {
    unordered_map<string, Trie> userTries;
    string username;
    char choice;

    cout << "Are you a new user (N) or existing user (E)? ";
    cin >> choice;

    if (choice == 'N' || choice == 'n') {
        cout << "Enter new username: ";
        cin >> username;
        userTries[username] = Trie();
        userTries[username].loadFromFile("dataset.txt");
    } 
    else if (choice == 'E' || choice == 'e') {
        cout << "Enter username: ";
        cin >> username;
        ifstream userFile(username + ".txt");
        if (userFile) {
            userTries[username].loadFromFile(username + ".txt");
        } 
        else {
            cout << "User not found. Creating a new account." << endl;
            userTries[username] = Trie();
            userTries[username].loadFromFile("dataset.txt");
        }
    } 
    
    else {
        cout << "Invalid choice. Exiting." << endl;
        return 0;
    }

    string fullInput;
    string prefix;
    char ch;
    Trie& currentTrie = userTries[username];

    cout << "\033[2J\033[1;1H";  
    cout << "Start typing (Press ESC to exit):" << endl;

    while (true) {
        ch = _getch();

        if (ch == 27)  

        if (isdigit(ch)  ) {  
            int index = ch - '1';  
            vector<string> suggestions = autocomplete(currentTrie, prefix);
            if (index >= 0 && index < suggestions.size()) {
                fullInput += suggestions[index] + " ";
                prefix.clear();

                displayLiveInput(fullInput, currentTrie);  //  display
                clearSuggestions();  
                continue;
            }
        }

        if (ch == ' ') {  
            if (!prefix.empty() && currentTrie.searchWord(prefix)) {
                currentTrie.increaseFrequency(prefix);  
            }
            fullInput += ' ';  
            prefix.clear();
        } 
        else if (ch == '\b' && !fullInput.empty()) { 
            if (!prefix.empty()) {
                prefix.pop_back();
            }
            fullInput.pop_back();  
            cout << "\b \b";  
        } 
        
        else if (isalnum(ch)) {  
            prefix += ch;
            fullInput += ch;
        }

        displayLiveInput(fullInput, currentTrie); 

        if (!prefix.empty()) {
            vector<string> suggestions = autocomplete(currentTrie, prefix);
            displaySuggestions(suggestions);  
        } 
        else {
            clearSuggestions();  // if no prefix
        }
    }

    currentTrie.saveToFile(username + ".txt"); 
    return 0;
}